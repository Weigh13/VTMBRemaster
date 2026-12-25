// openbl-bench: how long the simulation takes, without any drawing.
//
//   openbl-bench [game-dir] [--seconds N] [--log FILE] [map]...
//
// Each map is started as a new game, warmed up, then stepped at 30 steps a
// second of game time as fast as the machine can. The report gives the real
// time each step took. It is a LOWER bound for a frame: the renderer, the
// characters' posing, the NPCs' combat, the sound mixer and the UI are not
// run here.
//
// On the Switch it reads sdmc:/switch/openbl/game (the folder that holds
// Vampire/) and writes openbl-bench.log beside it.

#include "openbl/game/nav.hpp"
#include "openbl/game/npc_actions.hpp"
#include "openbl/game/npc_patrols.hpp"
#include "openbl/game/scripted_sequences.hpp"
#include "openbl/game/session.hpp"
#include "openbl/script/python_host.hpp"
#include "openbl/sim/player.hpp"
#include "openbl/sim/world.hpp"
#include "openbl/vfs/game_filesystem.hpp"

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#ifdef __SWITCH__
#include <malloc.h>
#include <switch.h>
#endif

using namespace openbl;

namespace {

using Clock = std::chrono::steady_clock;

double ms_since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::FILE* g_log = nullptr;

void say(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    std::fputs(line, stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
    if (g_log) {
        std::fputs(line, g_log);
        std::fputc('\n', g_log);
        std::fflush(g_log);
    }
#ifdef __SWITCH__
    consoleUpdate(nullptr);
#endif
}

// Memory in use, in MB; 0 where it is not known.
double used_mb() {
#ifdef __SWITCH__
    return static_cast<double>(mallinfo().uordblks) / (1024.0 * 1024.0);
#elif defined(__linux__)
    double kb = 0;
    if (std::FILE* f = std::fopen("/proc/self/status", "r")) {
        char line[256];
        while (std::fgets(line, sizeof(line), f)) {
            if (std::sscanf(line, "VmRSS: %lf", &kb) == 1) {
                break;
            }
        }
        std::fclose(f);
    }
    return kb / 1024.0;
#else
    return 0;
#endif
}

#ifdef __SWITCH__
void say_clocks() {
    if (R_FAILED(clkrstInitialize())) {
        return;
    }
    const auto mhz = [](PcvModuleId id) {
        ClkrstSession session;
        u32 hz = 0;
        if (R_SUCCEEDED(clkrstOpenSession(&session, id, 3))) {
            clkrstGetClockRate(&session, &hz);
            clkrstCloseSession(&session);
        }
        return static_cast<double>(hz) / 1e6;
    };
    say("clocks: CPU %.0f MHz, GPU %.0f MHz, memory %.0f MHz", mhz(PcvModuleId_CpuBus), mhz(PcvModuleId_GPU),
        mhz(PcvModuleId_EMC));
    clkrstExit();
}
#endif

struct Settings {
    std::string game_dir;
    std::string log;
    std::vector<std::string> maps;
    double seconds = 20.0;
};

bool g_cancel = false;

void bench_map(const vfs::GameFileSystem& gfs, const std::string& map, double seconds) {
    constexpr double kStep = 1.0 / 30.0;
    const auto load_start = Clock::now();
    game::SessionOptions options;
    options.clan = "Brujah";
    game::Session session(gfs, options);
    session.start(map);
    const double load_ms = ms_since(load_start);

    auto actions = std::make_unique<game::NpcActions>(gfs);
    auto graph = game::NavGraph::load(gfs, session.map());
    game::ScriptedSequences scripted;
    game::NpcPatrols patrols;
    const auto new_map = [&] {
        scripted.reset(graph ? &*graph : nullptr);
        patrols.reset(graph ? &*graph : nullptr);
    };
    new_map();

    double session_ms = 0, npc_ms = 0;
    const auto step = [&] {
        const auto t0 = Clock::now();
        const bool changed = session.advance(kStep);
        const auto t1 = Clock::now();
        if (changed) {
            actions = std::make_unique<game::NpcActions>(gfs);
            graph = game::NavGraph::load(gfs, session.map());
            new_map();
        }
        const auto now = static_cast<float>(session.world().time());
        const auto dt = static_cast<float>(kStep);
        scripted.update(session.world(), *actions, now, dt);
        patrols.update(session.world(), *actions, now, dt, [&](sim::EntityId id) {
            return scripted.possessed(id) ? game::NpcOwner::Scripted : game::NpcOwner::Idle;
        });
        actions->update(session.world(), now);
        scripted.take_log();
        patrols.take_log();
        const auto t2 = Clock::now();
        session_ms += std::chrono::duration<double, std::milli>(t1 - t0).count();
        npc_ms += std::chrono::duration<double, std::milli>(t2 - t1).count();
        return std::chrono::duration<double, std::milli>(t2 - t0).count();
    };

    // The first steps load models and start scripts; they are told apart.
    double first = 0;
    for (int i = 0; i < 60 && !g_cancel; ++i) {
        first = std::max(first, step());
    }
    session_ms = npc_ms = 0;
    std::vector<double> times;
    const auto run_start = Clock::now();
    while (static_cast<double>(times.size()) * kStep < seconds && !g_cancel && ms_since(run_start) < 90000) {
        times.push_back(step());
    }
    if (times.empty()) {
        return;
    }
    double sum = 0;
    for (const double t : times) {
        sum += t;
    }
    std::vector<double> sorted = times;
    std::sort(sorted.begin(), sorted.end());
    const auto at = [&](double q) {
        return sorted[static_cast<std::size_t>(q * static_cast<double>(sorted.size() - 1))];
    };
    const auto n = static_cast<double>(times.size());
    say("%-14s load %6.1f s | step avg %6.2f  p50 %6.2f  p95 %6.2f  p99 %6.2f  max %6.2f ms", map.c_str(),
        load_ms / 1000.0, sum / n, at(0.5), at(0.95), at(0.99), sorted.back());
    say("   world %.2f ms, npcs %.2f ms | warm-up worst %.0f ms | %d entities | %.0f MB | %d steps, ends on %s",
        session_ms / n, npc_ms / n, first, static_cast<int>(session.world().stats().entities), used_mb(),
        static_cast<int>(times.size()), session.map().c_str());
}

int run(const Settings& settings) {
    if (!settings.log.empty()) {
        g_log = std::fopen(settings.log.c_str(), "w");
    }
    int failures = 0;
    say("OpenBL speed test (simulation only, 30 steps a second; a 30 fps frame has 33.3 ms)");
#ifdef __SWITCH__
    say_clocks();
#endif
    try {
        say("reading the game's archives from %s", settings.game_dir.c_str());
        const auto start = Clock::now();
        const vfs::GameFileSystem gfs(settings.game_dir);
        say("%d archives mounted in %.1f s, %.0f MB", static_cast<int>(gfs.archives().size()), ms_since(start) / 1000.0,
            used_mb());
        for (const std::string& map : settings.maps) {
            if (g_cancel) {
                break;
            }
            say("%s: loading...", map.c_str());
            try {
                bench_map(gfs, map, settings.seconds);
            } catch (const std::exception& e) {
                say("%s: FAILED: %s", map.c_str(), e.what());
                ++failures;
            }
        }
    } catch (const std::exception& e) {
        say("FAILED: %s", e.what());
        ++failures;
    }
    say(failures == 0 ? "done" : "done, with failures");
    if (g_log) {
        std::fclose(g_log);
        g_log = nullptr;
    }
    return failures == 0 ? 0 : 1;
}

const std::vector<std::string> kDefaultMaps = {"sm_pawnshop_1", "sm_pier_1", "sm_hub_1", "la_hub_1", "hw_hub_1",
                                               "ch_hub_1"};

} // namespace

#ifdef __SWITCH__

extern "C" {
// The homebrew loader's main thread has a small stack; the run gets its own.
static Settings s_settings;
static volatile bool s_done = false;

static void bench_thread(void*) {
    run(s_settings);
    s_done = true;
}
}

int main() {
    consoleInit(nullptr);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    appletSetAutoSleepDisabled(true);

    s_settings.game_dir = "/switch/openbl/game";
    s_settings.log = "/switch/openbl/openbl-bench.log";
    s_settings.maps = kDefaultMaps;

    if (appletGetAppletType() != AppletType_Application && appletGetAppletType() != AppletType_SystemApplication) {
        std::printf("Started from the Album: too little memory.\n"
                    "Hold R while starting any game to open the Homebrew Menu instead.\n\n");
    }
    Thread thread;
    const Result rc = threadCreate(&thread, bench_thread, nullptr, nullptr, 16 * 1024 * 1024, 0x2C, -2);
    if (R_FAILED(rc)) {
        std::printf("cannot start the test: 0x%x\n", rc);
        s_done = true;
    } else {
        threadStart(&thread);
    }
    bool told = false;
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus) {
            break;
        }
        if (s_done && !told) {
            std::printf("\nPress + to exit. The log is sdmc:/switch/openbl/openbl-bench.log\n");
            consoleUpdate(nullptr);
            told = true;
        }
        svcSleepThread(50'000'000);
    }
    g_cancel = true;
    if (R_SUCCEEDED(rc)) {
        threadWaitForExit(&thread);
        threadClose(&thread);
    }
    appletSetAutoSleepDisabled(false);
    consoleExit(nullptr);
    return 0;
}

#else

int main(int argc, char** argv) {
    Settings settings;
    if (const char* dir = std::getenv("OPENBL_GAME_DIR")) {
        settings.game_dir = dir;
    }
    std::vector<std::string> plain;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--seconds" && i + 1 < argc) {
            settings.seconds = std::atof(argv[++i]);
        } else if (arg == "--log" && i + 1 < argc) {
            settings.log = argv[++i];
        } else if (std::error_code ec; settings.maps.empty() && std::filesystem::is_directory(argv[i], ec)) {
            settings.game_dir = arg;
        } else {
            settings.maps.emplace_back(arg);
        }
    }
    if (settings.game_dir.empty()) {
        std::fprintf(stderr, "usage: openbl-bench <game-dir> [--seconds N] [--log FILE] [map]...\n");
        return 2;
    }
    if (settings.maps.empty()) {
        settings.maps = kDefaultMaps;
    }
    return run(settings);
}

#endif
