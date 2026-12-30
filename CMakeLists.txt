# Builds the C++ relay (bin/main) and its unit tests (bin/testmain).

cmake_minimum_required(VERSION 3.24)
project(device_test_bench CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The $<1:...> stops Visual Studio from adding a Debug or Release subfolder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}/bin>")

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Everything except main(), so the program and the tests can share it.
add_library(relay_lib STATIC source/relay.cpp source/commands.cpp source/server.cpp)
target_include_directories(relay_lib PUBLIC headers)
if(WIN32)
    target_link_libraries(relay_lib PUBLIC ws2_32)
endif()

add_executable(relay_device app/main.cpp)
target_link_libraries(relay_device PRIVATE relay_lib)
set_target_properties(relay_device PROPERTIES OUTPUT_NAME main)
if(MINGW)
    # Lets main.exe run without the MinGW DLLs on the PATH.
    target_link_options(relay_device PRIVATE -static)
endif()

# Unit tests. Uses an installed GoogleTest, or downloads it.
include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    FIND_PACKAGE_ARGS NAMES GTest)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(relay_tests tests/testmain.cpp tests/relay_test.cpp tests/commands_test.cpp)
target_link_libraries(relay_tests PRIVATE relay_lib GTest::gtest)
set_target_properties(relay_tests PROPERTIES OUTPUT_NAME testmain)
add_test(NAME relay_tests COMMAND relay_tests)
