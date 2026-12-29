cmake_minimum_required(VERSION 3.21)
project(daemian LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

include(FetchContent)
FetchContent_Declare(
	googletest 
	GIT_REPOSITORY https://github.com/google/googletest.git 
	GIT_TAG v1.18.0)
FetchContent_MakeAvailable(googletest)

add_library(daemian_warnings INTERFACE)
target_compile_options(daemian_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
)

add_subdirectory(src/daemian_core)
add_subdirectory(src/daemian)
add_subdirectory(test)
