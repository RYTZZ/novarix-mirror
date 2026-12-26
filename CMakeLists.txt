cmake_minimum_required(VERSION 3.25)
project(NovarixMirror VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(SPDLOG_WCHAR_FILENAMES ON CACHE BOOL "" FORCE)
set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(spdlog GIT_REPOSITORY https://github.com/gabime/spdlog.git GIT_TAG v1.15.3 SYSTEM)
FetchContent_Declare(googletest GIT_REPOSITORY https://github.com/google/googletest.git GIT_TAG v1.17.0 SYSTEM)
FetchContent_MakeAvailable(spdlog googletest)

add_library(novarix_core STATIC
  engine/airplay/advertisement.cpp
  engine/decoding/mf_video_decoder.cpp
  engine/discovery/mdns_advertiser.cpp
  engine/networking/tcp_listener.cpp
  engine/platform/windows/network_interfaces.cpp
  engine/platform/windows/wasapi_output.cpp
  engine/rendering/d3d11_renderer.cpp
  engine/core/receiver.cpp)
target_include_directories(novarix_core PUBLIC engine/api engine)
target_compile_definitions(novarix_core PUBLIC NM_BUILD UNICODE _UNICODE NOMINMAX)
target_compile_options(novarix_core PRIVATE /W4 /WX /utf-8)
target_link_libraries(novarix_core PUBLIC dnsapi iphlpapi ws2_32 mfplat mfuuid mf wmcodecdspuuid d3d11 dxgi ole32)

add_library(novarix_engine SHARED engine/core/engine.cpp)
target_include_directories(novarix_engine PRIVATE engine/core)
target_compile_options(novarix_engine PRIVATE /W4 /WX /utf-8)
target_link_libraries(novarix_engine PRIVATE novarix_core spdlog::spdlog)

enable_testing()
add_executable(engine_tests tests/unit/engine_tests.cpp)
target_include_directories(engine_tests PRIVATE engine/api)
target_compile_options(engine_tests PRIVATE /W4 /WX /utf-8)
target_link_libraries(engine_tests PRIVATE novarix_engine GTest::gtest_main)

add_executable(core_tests tests/unit/core_tests.cpp)
target_compile_options(core_tests PRIVATE /W4 /WX /utf-8)
target_link_libraries(core_tests PRIVATE novarix_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(engine_tests)
gtest_discover_tests(core_tests)
