add_executable(openbl-bench main.cpp)
target_link_libraries(openbl-bench PRIVATE openbl::formats openbl::sim openbl::script openbl::game openbl::vfs openbl_options)

if(NINTENDO_SWITCH)
    nx_generate_nacp(openbl-bench.nacp
        NAME "OpenBL speed test"
        AUTHOR "OpenBL, Switch test by Weigh13"
        VERSION "${PROJECT_VERSION}")
    nx_create_nro(openbl-bench NACP openbl-bench.nacp)
endif()
