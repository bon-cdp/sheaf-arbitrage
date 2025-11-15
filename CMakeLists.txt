cmake_minimum_required(VERSION 3.15)
project(ArbitrageFinder CXX)

# Set C++ standard to C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Recommended: Enable warnings for good practice
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -mavx2)
endif()

# --- Core Library ---
# We compile our core logic into a library so it can be shared
# by the main executable and our tests.
add_library(arbitrage_lib src/solver.cpp)

# Make headers in the 'src' directory available to targets linking this library.
target_include_directories(arbitrage_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)


# --- Main Executable ---
# This builds the main program that we run.
add_executable(arb_finder src/main.cpp)
# Link our main executable against the core logic library.
target_link_libraries(arb_finder PRIVATE arbitrage_lib)


# --- Testing ---
# This section sets up GoogleTest.
enable_testing()
include(FetchContent)

# Download GoogleTest from GitHub
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0 # Using a specific, stable version is good practice
)
# Make the downloaded code available to our project
FetchContent_MakeAvailable(googletest)

# Create the test executable
add_executable(arb_tests tests/solver_tests.cpp)

# Link our test executable against our core library and GoogleTest
target_link_libraries(arb_tests PRIVATE arbitrage_lib gtest_main)

# Discover and add tests to CTest (CMake's test runner)

include(GoogleTest)

gtest_discover_tests(arb_tests)





# --- Optional Benchmarking ---





# This allows us to build the benchmark executable only when we pass a flag to CMake.





option(ENABLE_BENCHMARKS "Build the benchmark executable" OFF)











if(ENABLE_BENCHMARKS)





    message(STATUS "Benchmarks are enabled.")





    





    # Add the benchmark executable





    add_executable(arb_benchmark benchmark/benchmark.cpp)





    





    # Link it against our core library





    target_link_libraries(arb_benchmark PRIVATE arbitrage_lib)





endif()











# --- Optional Simulations ---





option(ENABLE_SIMULATIONS "Build the financial simulation executable" OFF)











if(ENABLE_SIMULATIONS)





    message(STATUS "Simulations are enabled.")





    





    add_executable(arb_simulation simulations/financial_simulation.cpp)





    





    target_link_libraries(arb_simulation PRIVATE arbitrage_lib)





endif()






