#pragma once

#include "openbl/rhi/rhi.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

namespace openbl::platform {
class Window;
}

namespace openbl::rhi {

struct VulkanOptions {
    // Enables VK_LAYER_KHRONOS_validation if it is installed.
    bool validation = false;
    bool vsync = true;
    // The most lines the frame is drawn with, the system stretching it over
    // the window; 0: the window's own (Device::set_render_height).
    std::uint32_t render_height = 0;
    // Where compiled pipelines are kept between runs; empty: nowhere.
    std::filesystem::path pipeline_cache;
};

// Throws std::runtime_error if no suitable Vulkan 1.3 device is available.
std::unique_ptr<Device> create_vulkan_device(platform::Window& window, const VulkanOptions& options);

} // namespace openbl::rhi
