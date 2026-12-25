#pragma once

// How much memory the program uses, for the performance report.

#include <cstdint>

namespace openbl::platform {

struct MemoryUse {
    std::uint64_t used = 0;  // Bytes the program has allocated; 0: not known.
    std::uint64_t total = 0; // Bytes it may use at most; 0: not known.
};

MemoryUse memory_use();

} // namespace openbl::platform
