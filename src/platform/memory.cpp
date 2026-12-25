#include "openbl/platform/memory.hpp"

#ifdef __SWITCH__
#include <malloc.h>
#include <switch.h>
#endif

namespace openbl::platform {

MemoryUse memory_use() {
    MemoryUse out;
#ifdef __SWITCH__
    // The heap is one block taken at the start, and the GPU's memory comes
    // out of it too: what malloc has handed out is what is used.
    out.used = static_cast<std::uint64_t>(mallinfo().uordblks);
    u64 total = 0;
    if (R_SUCCEEDED(svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0))) {
        out.total = total;
    }
#endif
    return out;
}

} // namespace openbl::platform
