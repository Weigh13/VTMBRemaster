# The game itself.
add_executable(VTMBRemastered main.cpp camera.cpp drive.cpp render_thread.cpp)
target_link_libraries(VTMBRemastered PRIVATE openbl::core openbl::render openbl::sim openbl::script openbl::game openbl::ui openbl::audio openbl::vfs openbl::platform openbl_glm openbl_options)
if(MSVC)
    # main.cpp holds more sections than an object file takes by default.
    target_compile_options(VTMBRemastered PRIVATE /bigobj)
endif()

openbl_add_shader(VTMBRemastered ${PROJECT_SOURCE_DIR}/shaders/textured.hlsl vert vs_main openbl_textured_vs)
openbl_add_shader(VTMBRemastered ${PROJECT_SOURCE_DIR}/shaders/textured.hlsl frag ps_main openbl_textured_ps)

if(NINTENDO_SWITCH)
    # The Switch's own main() starts the game's on a thread (switch_main.cpp).
    set_source_files_properties(main.cpp PROPERTIES COMPILE_DEFINITIONS "main=openbl_main")
    target_sources(VTMBRemastered PRIVATE switch_main.cpp)
    set(OPENBL_BUILD_ID "local" CACHE STRING "What the log calls this build")
    set_source_files_properties(switch_main.cpp PROPERTIES COMPILE_DEFINITIONS "OPENBL_BUILD_ID=\"${OPENBL_BUILD_ID}\"")
    target_link_options(VTMBRemastered PRIVATE -Wl,--wrap=__syscall_thread_create)
    nx_generate_nacp(openbl.nacp
        NAME "OpenBL"
        AUTHOR "OpenBL, Switch port by Weigh13"
        VERSION "${PROJECT_VERSION}")
    nx_create_nro(VTMBRemastered NACP openbl.nacp ICON ${CMAKE_CURRENT_SOURCE_DIR}/switch/icon.jpg OUTPUT ${CMAKE_BINARY_DIR}/openbl.nro)
endif()

if(WIN32)
    # A console program, so that a terminal shows its output and waits for it;
    # started from the desktop it has no console window (app.manifest,
    # platform::log_without_terminal). SDL3 does not need SDL_main with a
    # plain main().
    target_sources(VTMBRemastered PRIVATE app.manifest)
    set_target_properties(VTMBRemastered PROPERTIES WIN32_EXECUTABLE OFF)
endif()
