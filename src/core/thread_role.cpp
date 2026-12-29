#include "openbl/core/thread_role.hpp"

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace openbl::core {

#ifdef __SWITCH__
void set_thread_role(ThreadRole role, unsigned index) {
    // The game's main thread is at 0x2C on core 0 (switch_main.cpp); what is
    // decoded in the background stays at 0x3B, on whatever core is free.
    u32 priority = 0x2D;
    s32 core = 1;
    switch (role) {
    case ThreadRole::Audio:
        priority = 0x2B;
        core = 2;
        break;
    case ThreadRole::Render:
        break;
    case ThreadRole::Worker:
        // Over the render thread's: at one priority a core is not shared
        // out in turns, and a worker that had waited for a lock for a moment
        // got its core back only when the render thread was done, the main
        // thread waiting for it meanwhile (frames 16 or 33 ms late).
        priority = 0x2C;
        core = index % 2 == 0 ? 2 : 1;
        break;
    }
    u64 allowed = 0;
    if (R_SUCCEEDED(svcGetInfo(&allowed, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0)) && (allowed & (1ull << core))) {
        svcSetThreadCoreMask(CUR_THREAD_HANDLE, core, static_cast<u32>(allowed & 7));
    }
    svcSetThreadPriority(CUR_THREAD_HANDLE, priority);
}
#else
void set_thread_role(ThreadRole, unsigned) {}
#endif

} // namespace openbl::core
