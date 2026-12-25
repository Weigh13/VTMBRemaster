// The Switch has no dynamic loader and newlib no <dlfcn.h>; volk.c includes it
// for volkInitialize, which the Switch build does not call: the Vulkan driver is
// linked in (src/rhi/vulkan/vulkan_switch.cpp).
#pragma once
#define RTLD_NOW 0
#define RTLD_LOCAL 0
static inline void* dlopen(const char*, int) { return 0; }
static inline void* dlsym(void*, const char*) { return 0; }
static inline int dlclose(void*) { return 0; }
