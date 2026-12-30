#include <gtest/gtest.h>

#include "daemian/user_state.h"

TEST(UserStateTest, ToStringReturnsStateName) {
  EXPECT_EQ(daemian::to_string(daemian::UserState::Active), "Active");
  EXPECT_EQ(daemian::to_string(daemian::UserState::Away), "Away");
}
