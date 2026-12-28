// The Switch's Vulkan driver (Mesa's NVK) is a static library without a loader:
// its entry point comes from the link, not from a shared library.
//
// Apart from vulkan_device.cpp, whose volk.h declares its own function pointers
// by the same names (in volk's namespace: VOLK_NAMESPACE).
#include <vulkan/vulkan_core.h>

#include <switch.h>

#include <cstdint>

namespace openbl::rhi {

PFN_vkGetInstanceProcAddr linked_vulkan_entry() {
    return &vkGetInstanceProcAddr;
}

// How many of the screen's refreshes each frame shown stays for, at least.
void set_swap_interval(std::uint32_t refreshes) {
    nwindowSetSwapInterval(nwindowGetDefault(), refreshes);
}

} // namespace openbl::rhi
