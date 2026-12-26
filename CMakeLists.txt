cmake_minimum_required(VERSION 3.21)
project(daemian LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

include(FetchContent)
FetchContent_Declare(
	googletest 
	GIT_REPOSITORY https://github.com/google/googletest.git 
	GIT_TAG v1.18.0)
FetchContent_MakeAvailable(googletest)

add_subdirectory(src/daemian_core)
add_subdirectory(src/daemian)
add_subdirectory(test)
