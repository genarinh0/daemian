#include <gtest/gtest.h>

#include "daemian/user_state.h"
#include "daemian/user_state_tracker.h"

TEST(UserStateTrackerTest, NewTrackerStartsActive) {
  daemian::UserStateTracker tracker;
  EXPECT_EQ(tracker.state(), daemian::UserState::Active);
}

TEST(UserStateTrackerTest, IdledChangesToAwayAndReturnsTrue) {
  daemian::UserStateTracker tracker;
  EXPECT_TRUE(tracker.on_event(daemian::IdleEvent::Idled));
  EXPECT_EQ(tracker.state(), daemian::UserState::Away);
}

TEST(UserStateTrackerTest, IdledKeepsAwayAndReturnsFalse) {
  daemian::UserStateTracker tracker;
  tracker.on_event(daemian::IdleEvent::Idled);

  EXPECT_FALSE(tracker.on_event(daemian::IdleEvent::Idled));
  EXPECT_EQ(tracker.state(), daemian::UserState::Away);
}

TEST(UserStateTrackerTest, ResumedChangesToActiveAndReturnsTrue) {
  daemian::UserStateTracker tracker;
  tracker.on_event(daemian::IdleEvent::Idled);
  
  EXPECT_TRUE(tracker.on_event(daemian::IdleEvent::Resumed));
  EXPECT_EQ(tracker.state(), daemian::UserState::Active);
}

TEST(UserStateTrackerTest, ResumedKeepsActiveAndReturnsFalse) {
  daemian::UserStateTracker tracker;
  EXPECT_FALSE(tracker.on_event(daemian::IdleEvent::Resumed));
  EXPECT_EQ(tracker.state(), daemian::UserState::Active);
}