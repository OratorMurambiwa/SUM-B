# Basic CMake setup for the sum benchmark
cmake_minimum_required(VERSION 3.16)
project(sum_bench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

add_executable(sum_bench src/main.cpp)
target_link_libraries(sum_bench PRIVATE OpenMP::OpenMP_CXX)
