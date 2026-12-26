#include <gtest/gtest.h>

#include "greetings.h"

TEST(InitialTests, TestSetup) {
  EXPECT_EQ(greetings("Daemian"), "Hello, Daemian.");
}
