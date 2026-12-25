# The renderer's dependencies for the Switch (Dependencies.cmake has the others').
set(OPENBL_SWITCH_PREFIX "/opt/switch" CACHE PATH "Where SDL3 and the Vulkan driver for the Switch are")
set(OPENBL_GLSLANG "glslang" CACHE STRING "A glslang that runs on the machine that builds")

set(SDL3_DIR ${OPENBL_SWITCH_PREFIX}/lib/cmake/SDL3)
find_package(SDL3 CONFIG REQUIRED COMPONENTS SDL3-static)
set(Vulkan_DIR ${OPENBL_SWITCH_PREFIX}/lib/cmake/Vulkan)
find_package(Vulkan CONFIG REQUIRED)

find_program(OPENBL_GLSLANG_PATH NAMES ${OPENBL_GLSLANG} REQUIRED NO_CMAKE_FIND_ROOT_PATH)
add_executable(glslang-standalone IMPORTED GLOBAL)
set_target_properties(glslang-standalone PROPERTIES IMPORTED_LOCATION ${OPENBL_GLSLANG_PATH})

FetchContent_Declare(volk
    GIT_REPOSITORY https://github.com/zeux/volk.git
    GIT_TAG vulkan-sdk-1.4.363.0
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR openbl-no-cmake)
FetchContent_Declare(VulkanHeaders
    GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
    GIT_TAG vulkan-sdk-1.4.363.0
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR openbl-no-cmake)
FetchContent_Declare(vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG v3.4.0
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR openbl-no-cmake)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR openbl-no-cmake)
FetchContent_MakeAvailable(volk VulkanHeaders vma glm)

# In its own namespace: the driver is linked in, with functions by the names
# volk gives its pointers. That takes volk as C++.
set_source_files_properties(${volk_SOURCE_DIR}/volk.c PROPERTIES LANGUAGE CXX)
add_library(volk STATIC ${volk_SOURCE_DIR}/volk.c)
target_compile_definitions(volk PUBLIC VOLK_NAMESPACE)
target_include_directories(volk SYSTEM PUBLIC ${volk_SOURCE_DIR} ${vulkanheaders_SOURCE_DIR}/include)
target_include_directories(volk BEFORE PRIVATE ${PROJECT_SOURCE_DIR}/src/platform/switch/include)
target_compile_options(volk PRIVATE -w)

add_library(openbl_vma INTERFACE)
target_include_directories(openbl_vma SYSTEM INTERFACE ${vma_SOURCE_DIR}/include)

add_library(openbl_glm INTERFACE)
target_include_directories(openbl_glm SYSTEM INTERFACE ${glm_SOURCE_DIR})
target_compile_definitions(openbl_glm INTERFACE GLM_FORCE_DEPTH_ZERO_TO_ONE GLM_FORCE_RADIANS GLM_ENABLE_EXPERIMENTAL)
