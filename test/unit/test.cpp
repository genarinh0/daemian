#include <gtest/gtest.h>

#include "daemian/greetings.h"

TEST(InitialTests, TestSetup) {
  EXPECT_EQ(greetings("Daemian"), "Hello, Daemian.");
}
