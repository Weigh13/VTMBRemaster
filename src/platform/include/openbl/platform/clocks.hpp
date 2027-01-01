#pragma once

#include <atomic>

namespace openbl::platform {

// The speeds of a console's parts (MHz), which its system, docking and
// overclocking tools change while the program runs. Filled by the program's
// own start where there is something to ask (src/app/switch_main.cpp, once a
// second); 0: not known.
struct Clocks {
    std::atomic<int> cpu{0}, gpu{0}, memory{0};
};
inline Clocks clocks;

} // namespace openbl::platform
