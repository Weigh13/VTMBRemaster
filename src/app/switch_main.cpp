// The Switch's start: a small menu for what to load, a log on the SD card, and
// the game on a thread with a stack of its own.
//
// Everything is in sdmc:/switch/openbl/: game/ (the folder holding Vampire/),
// user/ (saves and settings), logs/ (one a run) and, if there is one,
// args.txt (more command-line options, separated by white space).
//
// main.cpp's main() is compiled as openbl_main here (src/app/CMakeLists.txt).

#include <switch.h>

#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cxxabi.h>
#include <exception>
#include <fstream>
#include <iostream>
#include <mutex>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>

int openbl_main(int argc, char** argv);

namespace {

constexpr const char* kFolder = "/switch/openbl";
constexpr const char* kLogs = "/switch/openbl/logs";
bool g_measure = false; // L was held: the graphics' costs (OPENBL_MEASURE).

// What the game says (std::cout, std::cerr), kept in memory and written to
// the card by a thread of its own, twice a second: written as it was said,
// a line cost the frame it was said in up to 30 ms.
class LogBuffer final : public std::streambuf {
public:
    void start() {
        running_ = true;
        thread_ = std::thread([this] { // (At the least urgent priority, as every thread starts.)
            while (running_) {
                svcSleepThread(500'000'000);
                write();
            }
        });
    }
    void stop() {
        running_ = false;
        if (thread_.joinable()) {
            thread_.join();
        }
        write();
    }
    // `crashed`: from wherever the program stopped, so without waiting for
    // who may never let go.
    void write(bool crashed = false) {
        if (crashed) {
            if (const bool mine = mutex_.try_lock(); mine || !text_.empty()) {
                std::fwrite(text_.data(), 1, text_.size(), stdout);
                if (mine) {
                    text_.clear();
                    mutex_.unlock();
                }
            }
            return;
        }
        std::string out;
        {
            const std::lock_guard lock(mutex_);
            out.swap(text_);
        }
        if (!out.empty()) {
            std::fwrite(out.data(), 1, out.size(), stdout);
            std::fflush(stdout);
        }
    }

protected:
    int_type overflow(int_type c) override {
        if (c != traits_type::eof()) {
            const std::lock_guard lock(mutex_);
            text_.push_back(static_cast<char>(c));
        }
        return traits_type::not_eof(c);
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        const std::lock_guard lock(mutex_);
        text_.append(s, static_cast<std::size_t>(n));
        return n;
    }
    int sync() override { return 0; }

private:
    std::mutex mutex_;
    std::string text_;
    std::atomic<bool> running_{false};
    std::thread thread_;
};
LogBuffer g_log;

void log_line(const char* text) {
    g_log.write(true);
    std::fputs(text, stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
    fsync(fileno(stdout));
}

// The program's first address: the log gives addresses from here, as
// aarch64-none-elf-addr2line takes them (with the build's .elf).
std::uintptr_t image_base() {
    MemoryInfo info{};
    u32 page = 0;
    if (R_FAILED(svcQueryMemory(&info, &page, reinterpret_cast<u64>(&openbl_main)))) {
        return 0;
    }
    return info.addr;
}

void log_backtrace(std::uintptr_t frame) {
    const std::uintptr_t base = image_base();
    char line[96];
    for (int i = 0; i < 24 && frame && (frame & 15) == 0; ++i) {
        MemoryInfo info{};
        u32 page = 0;
        if (R_FAILED(svcQueryMemory(&info, &page, frame)) || !(info.perm & Perm_R)) {
            break;
        }
        const auto* at = reinterpret_cast<const std::uintptr_t*>(frame);
        std::snprintf(line, sizeof(line), "  called from 0x%llx", static_cast<unsigned long long>(at[1] - base));
        log_line(line);
        if (at[0] <= frame) {
            break;
        }
        frame = at[0];
    }
}

[[noreturn]] void on_terminate() {
    log_line("=== terminated by an error nothing caught");
    if (std::type_info* type = abi::__cxa_current_exception_type()) {
        log_line(type->name());
        try {
            throw;
        } catch (const std::exception& e) {
            log_line(e.what());
        } catch (...) {
        }
    }
    log_backtrace(reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0)));
    std::abort();
}

// The faster of the GPU speeds the system lets games choose in handheld mode
// (460 MHz; it starts them at 307). Docked keeps its own, 768 MHz. Not
// overclocking: both are the system's own configurations.
void set_clocks() {
    if (R_SUCCEEDED(apmInitialize())) {
        const Result rc = apmSetPerformanceConfiguration(ApmPerformanceMode_Normal, 0x92220007);
        std::printf("handheld GPU speed: %s (0x%x)\n", R_SUCCEEDED(rc) ? "asked for 460 MHz" : "refused", rc);
        // Left open: the configuration lasts as long as the session.
    }
    if (R_SUCCEEDED(clkrstInitialize())) {
        const auto mhz = [](PcvModuleId id) {
            ClkrstSession session;
            u32 hz = 0;
            if (R_SUCCEEDED(clkrstOpenSession(&session, id, 3))) {
                clkrstGetClockRate(&session, &hz);
                clkrstCloseSession(&session);
            }
            return static_cast<double>(hz) / 1e6;
        };
        std::printf("clocks: CPU %.0f, GPU %.0f, memory %.0f MHz\n", mhz(PcvModuleId_CpuBus), mhz(PcvModuleId_GPU),
                    mhz(PcvModuleId_EMC));
        clkrstExit();
    }
}

struct Choice {
    u64 button;
    const char* text;
    const char* map; // Null: the main menu.
};
constexpr Choice kChoices[] = {
    {HidNpadButton_X, "X       Santa Monica", "sm_hub_1"},
    {HidNpadButton_Y, "Y       Downtown", "la_hub_1"},
    {HidNpadButton_Up, "Up      Hollywood", "hw_hub_1"},
    {HidNpadButton_Right, "Right   Chinatown", "ch_hub_1"},
    {HidNpadButton_A, "A       Santa Monica pier", "sm_pier_1"},
    {HidNpadButton_B, "B       the game's main menu (your own game)", nullptr},
};

// A page of text, until + or B.
void say_and_wait(const std::string& text) {
    consoleInit(nullptr);
    std::printf("\n  OpenBL for Switch, build " OPENBL_BUILD_ID "\n\n%s\n  + or B: close\n", text.c_str());
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & (HidNpadButton_Plus | HidNpadButton_B)) {
            break;
        }
        consoleUpdate(nullptr);
    }
    consoleExit(nullptr);
}

bool there(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (f) {
        std::fclose(f);
    }
    return f != nullptr;
}

// Why the game cannot start, for who is setting it up; empty: it can.
std::string cannot_start() {
    if (const AppletType type = appletGetAppletType();
        type != AppletType_Application && type != AppletType_SystemApplication) {
        return "  Started from the Album, there is too little memory to run.\n\n"
               "  Close this, then hold R while starting any installed game, keep holding it\n"
               "  until the Homebrew Menu opens, and start OpenBL from there.\n";
    }
    if (there("/switch/openbl/game/Vampire/pack000.vpk")) {
        return {};
    }
    std::string text = "  The game's files were not found. You need your own copy of\n"
                       "  Vampire: The Masquerade - Bloodlines (Steam, GOG or disc).\n\n"
                       "  Copy its Vampire folder to the SD card so that this file is there:\n\n"
                       "  sdmc:/switch/openbl/game/Vampire/pack000.vpk\n";
    if (there("/switch/openbl/game/pack000.vpk")) {
        text += "\n  (Found it in game/ itself: the folder named Vampire is missing in between.)\n";
    } else if (there("/switch/openbl/Vampire/pack000.vpk")) {
        text += "\n  (Found it in openbl/Vampire: move that Vampire folder into openbl/game.)\n";
    }
    return text;
}

// The test menu: L held as it starts.
bool test_menu_wanted() {
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    for (int i = 0; i < 10; ++i) { // (The first readings can be empty.)
        padUpdate(&pad);
        if (padGetButtons(&pad) & HidNpadButton_L) {
            return true;
        }
        svcSleepThread(20'000'000);
    }
    return false;
}

// Null: leave.
const Choice* choose() {
    consoleInit(nullptr);
    std::printf("\n  OpenBL for Switch: test build " OPENBL_BUILD_ID "\n\n");
    for (const Choice& c : kChoices) {
        std::printf("  %s\n", c.text);
    }
    std::printf("  +       leave\n\n"
                "  The places start a new character there, without the story so far. Their saves\n"
                "  are kept apart, in switch/openbl/test: yours are not touched.\n\n"
                "  In the game: left stick walks, right stick looks, A uses or picks, R attacks,\n"
                "  + is the menu. Hold + and - together to quit.\n\n"
                "  To MEASURE: hold L while choosing a map. It then tries each graphics option\n"
                "  by itself for about two minutes, hands off, and closes when it is done.\n\n"
                "  Each run's log is in sdmc:%s\n",
                kLogs);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    const Choice* chosen = nullptr;
    while (appletMainLoop()) {
        padUpdate(&pad);
        const u64 down = padGetButtonsDown(&pad);
        if (down & HidNpadButton_Plus) {
            break;
        }
        for (const Choice& c : kChoices) {
            if (down & c.button) {
                chosen = &c;
                g_measure = (padGetButtons(&pad) & HidNpadButton_L) != 0;
            }
        }
        if (chosen) {
            std::printf("\n  Loading...\n");
            consoleUpdate(nullptr);
            break;
        }
        consoleUpdate(nullptr);
    }
    consoleExit(nullptr);
    return chosen;
}

std::vector<std::string> g_arguments;
int g_result = 0;

void game_thread(void*) {
    std::vector<char*> argv;
    for (std::string& a : g_arguments) {
        argv.push_back(a.data());
    }
    argv.push_back(nullptr);
    g_result = openbl_main(static_cast<int>(g_arguments.size()), argv.data());
}

} // namespace

extern "C" {

// libnx gives a thread made without a size (every std::thread) 128 KB, less
// than the renderer and the driver's compiler need. Linked with
// --wrap=__syscall_thread_create.
struct __pthread_t;
int __real___syscall_thread_create(struct __pthread_t** thread, void* (*func)(void*), void* arg, void* stack,
                                   size_t size);
int __wrap___syscall_thread_create(struct __pthread_t** thread, void* (*func)(void*), void* arg, void* stack,
                                   size_t size) {
    constexpr size_t kLeast = 8 * 1024 * 1024;
    return __real___syscall_thread_create(thread, func, arg, stack, !stack && size < kLeast ? kLeast : size);
}

// A crash: where, for the log.
alignas(16) u8 __nx_exception_stack[0x10000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);
void __libnx_exception_handler(ThreadExceptionDump* ctx) {
    char line[160];
    const std::uintptr_t base = image_base();
    std::snprintf(line, sizeof(line), "=== crashed: error 0x%x at 0x%llx, address 0x%llx", ctx->error_desc,
                  static_cast<unsigned long long>(ctx->pc.x - base), static_cast<unsigned long long>(ctx->far.x));
    log_line(line);
    std::snprintf(line, sizeof(line), "  called from 0x%llx", static_cast<unsigned long long>(ctx->lr.x - base));
    log_line(line);
    log_backtrace(ctx->fp.x);
}

} // extern "C"

int main() {
    chdir(kFolder);
    if (const std::string why = cannot_start(); !why.empty()) {
        say_and_wait(why);
        return 0;
    }
    // Straight to the game's own menu.
    constexpr Choice kGame{0, "", nullptr};
    const Choice* choice = test_menu_wanted() ? choose() : &kGame;
    if (!choice) {
        return 0;
    }

    const bool docked = appletGetOperationMode() == AppletOperationMode_Console;
    // A log of its own for each run, named by when and what.
    mkdir(kLogs, 0777);
    char when[32] = "unknown";
    const std::time_t now = std::time(nullptr);
    if (const std::tm* t = std::localtime(&now)) {
        std::strftime(when, sizeof(when), "%Y-%m-%d_%H-%M-%S", t);
    }
    const std::string log = std::string(kLogs) + "/" + when + "_" + (choice->map ? choice->map : "menu") +
                            (docked ? "_docked" : "_handheld") + (g_measure ? "_measure" : "") + ".log";
    std::freopen(log.c_str(), "w", stdout);
    std::setvbuf(stdout, nullptr, _IOLBF, 4096);
    // The errors into the same file, through the same handle: the system
    // does not open a file being written a second time, so they were lost.
    dup2(fileno(stdout), fileno(stderr));
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    std::streambuf* const direct = std::cout.rdbuf(&g_log);
    std::cerr.rdbuf(&g_log);
    g_log.start();
    std::set_terminate(on_terminate);
    setenv("OPENBL_FRAME_REPORT", "5", 0);

    // The frame is the screen's: 720 lines in the hands, 1080 docked, with
    // the interface at that; the view under it as large as the GPU has time
    // for at 30 frames a second (SceneScaler in main.cpp).
    setenv("OPENBL_RENDER_HEIGHT", g_measure ? "720" : "1080", 0);
    setenv("OPENBL_SCENE_ADAPT", g_measure ? "0" : "1", 0);
    setenv("OPENBL_SCENE_SMALL", "0.667-1.0", 0);
    setenv("OPENBL_SCENE_LARGE", "0.534-1.0", 0);
    setenv("OPENBL_SAMPLES_ADAPT", g_measure ? "0" : "1", 0);
    setenv("OPENBL_SWAP_INTERVAL", "2", 0);
    setenv("OPENBL_DEPTH_FIRST", "1", 0);
    setenv("OPENBL_ANISOTROPY", "4", 0);
    setenv("OPENBL_MONITOR_EVERY", "3", 0);
    setenv("OPENBL_WATER_PLAIN", "1", 0);
    setenv("OPENBL_WATER_SCALE", docked ? "0.4" : "0.5", 0);
    setenv("OPENBL_GPU_PARTS", "1", 0);
    setenv("OPENBL_PIPELINE_CACHE", "/switch/openbl/user/pipelines.bin", 0);
    // The main and the render thread have a core each; these take what is left.
    setenv("OPENBL_WORKERS", "2", 0);
    setenv("OPENBL_LATE_ACQUIRE", "1", 0);
    setenv("OPENBL_LAZY_PARTICLES", "1", 0);
    setenv("OPENBL_LAZY_NPCS", "1", 0);
    setenv("OPENBL_TEXT_SCALE", "1.34", 0);
    if (g_measure) {
        setenv("OPENBL_MEASURE", "1", 1);
    }
    mkdir("/switch/openbl/user", 0777);

    std::printf("OpenBL for Switch, build %s, %s\n", OPENBL_BUILD_ID, docked ? "docked" : "handheld");

    g_arguments = {"openbl", "--game", "/switch/openbl/game", "--no-mods", "--user-dir", "/switch/openbl/user",
                   "--size", docked ? "1920x1080" : "1280x720"};
    if (choice->map) {
        // Their quick save and autosave would replace the player's.
        const std::string test = "/switch/openbl/test";
        mkdir(test.c_str(), 0777);
        mkdir((test + "/cfg").c_str(), 0777);
        for (const char* name : {"/cfg/config.cfg", "/cfg/switch-graphics.txt"}) {
            if (std::ifstream in("/switch/openbl/user" + std::string(name), std::ios::binary); in) {
                std::ofstream(test + name, std::ios::binary) << in.rdbuf();
            }
        }
        g_arguments[5] = test;
        g_arguments.insert(g_arguments.end(), {"--map", choice->map, "--walk"});
    }
    if (std::ifstream file("/switch/openbl/args.txt"); file) {
        std::string word;
        while (file >> word) {
            // NAME=VALUE in capitals: a variable; anything else an option.
            const std::size_t equals = word.find('=');
            if (equals != std::string::npos && word.rfind("OPENBL_", 0) == 0) {
                setenv(word.substr(0, equals).c_str(), word.c_str() + equals + 1, 1);
            } else {
                g_arguments.push_back(word);
            }
        }
    }
    std::printf("started with:");
    for (const std::string& a : g_arguments) {
        std::printf(" %s", a.c_str());
    }
    std::printf("\n");

    set_clocks();
    appletSetMediaPlaybackState(true); // The screen does not dim during a long load.
    Thread thread;
    Result rc = threadCreate(&thread, game_thread, nullptr, nullptr, 16 * 1024 * 1024, 0x2C, -2);
    if (R_SUCCEEDED(rc)) {
        rc = threadStart(&thread);
        if (R_SUCCEEDED(rc)) {
            threadWaitForExit(&thread);
        }
        threadClose(&thread);
    }
    if (R_FAILED(rc)) {
        std::printf("cannot start the game's thread: 0x%x\n", rc);
    }
    appletSetMediaPlaybackState(false);
    g_log.stop();
    std::cout.rdbuf(direct);
    std::cerr.rdbuf(direct);
    std::printf("ended with %d\n", g_result);
    std::fflush(stdout);
    fsync(fileno(stdout));
    if (g_result != 0 || R_FAILED(rc)) {
        // (The system's own error page: the console's output is the log now.)
        const std::string where = "What happened is in the log:\nsdmc:" + log + "\n\nPlease attach it if you report this.";
        ErrorApplicationConfig page;
        if (R_SUCCEEDED(errorApplicationCreate(&page, "The game stopped because of an error.", where.c_str()))) {
            errorApplicationShow(&page);
        }
    }
    return 0;
}
