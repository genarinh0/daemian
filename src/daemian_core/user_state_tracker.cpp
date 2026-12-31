#include "daemian/user_state.h"
#include "daemian/user_state_tracker.h"

namespace daemian {

UserState UserStateTracker::state() const {
  return state_;
}

bool UserStateTracker::on_event(IdleEvent event) {
  const UserState prevState = state_;

  switch (event) {
    case IdleEvent::Idled:
      state_ = UserState::Away;
      break;
    case IdleEvent::Resumed:
      state_ = UserState::Active;
      break;
  }

  return prevState != state_;
}

}
