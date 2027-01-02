add_executable(daemian_test unit/test.cpp unit/user_state_test.cpp unit/user_state_tracker_test.cpp)
target_link_libraries(daemian_test PRIVATE daemian_core GTest::gtest_main daemian_warnings)

include(GoogleTest)
gtest_discover_tests(daemian_test)
