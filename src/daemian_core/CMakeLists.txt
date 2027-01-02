add_library(daemian_core STATIC greetings.cpp user_state.cpp user_state_tracker.cpp)

target_include_directories(daemian_core PUBLIC include)

target_link_libraries(daemian_core PRIVATE daemian_warnings)

