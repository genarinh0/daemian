#pragma once
#include "daemian/user_state.h"

namespace daemian {

enum class IdleEvent {
  Idled,
  Resumed
};

class UserStateTracker {
  public:
    UserState state() const;
    bool on_event(IdleEvent event);

  private:
    UserState state_ = UserState::Active;
};

}
