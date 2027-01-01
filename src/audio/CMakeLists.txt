add_library(openbl_audio binaural.cpp dsp.cpp limiter.cpp loudness.cpp resampler.cpp reverb.cpp spatial.cpp)
add_library(openbl::audio ALIAS openbl_audio)

target_include_directories(openbl_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(openbl_audio PUBLIC openbl::formats PRIVATE openbl_options)
# The mixer opens the sound device; what only simulates (openbl-bench) does without.
if(OPENBL_BUILD_GAME)
    target_sources(openbl_audio PRIVATE mixer.cpp)
    target_link_libraries(openbl_audio PRIVATE SDL3::SDL3-static openbl::core)
endif()
