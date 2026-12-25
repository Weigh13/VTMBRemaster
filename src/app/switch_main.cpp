// The Switch's start: a small menu for what to load, a log on the SD card, and
// the game on a thread with a stack of its own.
//
// Everything is in sdmc:/switch/openbl/: game/ (the folder holding Vampire/),
// user/ (saves and settings), openbl.log (this run's) and, if there is one,
// args.txt (more command-line options, separated by white space).
//
// main.cpp's main() is compiled as openbl_main here (src/app/CMakeLists.txt).

#include <switch.h>

#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cxxabi.h>
#include <exception>
#include <fstream>
#include <string>
#include <vector>

int openbl_main(int argc, char** argv);

namespace {

constexpr const char* kFolder = "/switch/openbl";
constexpr const char* kLog = "/switch/openbl/openbl.log";

void log_line(const char* text) {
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

struct Choice {
    u64 button;
    const char* text;
    const char* map; // Null: the main menu.
};
constexpr Choice kChoices[] = {
    {HidNpadButton_A, "A   Santa Monica pier (start here: the smallest)", "sm_pier_1"},
    {HidNpadButton_X, "X   Santa Monica", "sm_hub_1"},
    {HidNpadButton_Y, "Y   Downtown", "la_hub_1"},
    {HidNpadButton_B, "B   the game's main menu", nullptr},
};

// Null: leave.
const Choice* choose(const std::string& notice) {
    consoleInit(nullptr);
    std::printf("\n  OpenBL for Switch: first picture test\n\n");
    if (!notice.empty()) {
        std::printf("  %s\n\n", notice.c_str());
    }
    if (const AppletType type = appletGetAppletType();
        type != AppletType_Application && type != AppletType_SystemApplication) {
        std::printf("  Started from the Album: there is too little memory to run.\n"
                    "  Hold R while starting any game to open the Homebrew Menu instead.\n\n");
    }
    for (const Choice& c : kChoices) {
        std::printf("  %s\n", c.text);
    }
    std::printf("  +   leave\n\n"
                "  In the game: left stick walks, right stick looks, A uses or picks, R attacks,\n"
                "  + is the menu. Hold + and - together to quit.\n"
                "  The first start can take a while. The log is sdmc:%s\n",
                kLog);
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
    constexpr size_t kLeast = 2 * 1024 * 1024;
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
    std::string notice;
    if (std::FILE* pack = std::fopen("/switch/openbl/game/Vampire/pack000.vpk", "rb")) {
        std::fclose(pack);
    } else {
        notice = "The game's files are missing: sdmc:/switch/openbl/game/Vampire/pack000.vpk";
    }
    const Choice* choice = choose(notice);
    if (!choice) {
        return 0;
    }

    std::freopen(kLog, "w", stdout);
    std::freopen(kLog, "a", stderr);
    std::setvbuf(stdout, nullptr, _IOLBF, 4096);
    std::setvbuf(stderr, nullptr, _IOLBF, 1024);
    std::set_terminate(on_terminate);
    setenv("OPENBL_FRAME_REPORT", "5", 0);

    const bool docked = appletGetOperationMode() == AppletOperationMode_Console;
    std::printf("OpenBL for Switch, build %s, %s\n", OPENBL_BUILD_ID, docked ? "docked" : "handheld");

    g_arguments = {"openbl", "--game", "/switch/openbl/game", "--no-mods", "--user-dir", "/switch/openbl/user",
                   "--size", docked ? "1920x1080" : "1280x720"};
    if (choice->map) {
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
    std::printf("ended with %d\n", g_result);
    std::fflush(stdout);
    fsync(fileno(stdout));
    return 0;
}
