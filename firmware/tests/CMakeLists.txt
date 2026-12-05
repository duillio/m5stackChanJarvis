cmake_minimum_required(VERSION 3.16)

project(stackchan_firmware_tests LANGUAGES CXX)

enable_testing()

add_executable(motion_math_test
    motion_math_test.cpp
    ../main/stackchan/motion/motion_math.cpp
)

target_include_directories(motion_math_test PRIVATE
    ../main
)

target_compile_features(motion_math_test PRIVATE cxx_std_17)

add_test(NAME motion_math_test COMMAND $<TARGET_FILE:motion_math_test>)

add_executable(jarvis_engine_test
    jarvis_engine_test.cpp
    ../main/jarvis/jarvis_types.cpp
    ../main/jarvis/theme_engine.cpp
    ../main/jarvis/audio_visualizer.cpp
    ../main/jarvis/avatar_renderer.cpp
    ../main/jarvis/motion_engine.cpp
)

target_include_directories(jarvis_engine_test PRIVATE
    ../main
)

target_compile_features(jarvis_engine_test PRIVATE cxx_std_17)

add_test(NAME jarvis_engine_test COMMAND $<TARGET_FILE:jarvis_engine_test>)
