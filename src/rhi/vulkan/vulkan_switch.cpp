// The Switch's Vulkan driver (Mesa's NVK) is a static library without a loader:
// its entry point comes from the link, not from a shared library.
//
// Apart from vulkan_device.cpp, whose volk.h declares its own function pointers
// by the same names (in volk's namespace: VOLK_NAMESPACE).
#include <vulkan/vulkan_core.h>

namespace openbl::rhi {

PFN_vkGetInstanceProcAddr linked_vulkan_entry() {
    return &vkGetInstanceProcAddr;
}

} // namespace openbl::rhi
