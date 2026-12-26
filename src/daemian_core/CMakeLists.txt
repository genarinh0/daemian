add_library(daemian_core STATIC greetings.cpp)

target_include_directories(daemian_core PUBLIC include)
target_include_directories(daemian_core PRIVATE internal)

