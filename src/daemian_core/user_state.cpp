#include "daemian/user_state.h"
#include <string_view>

namespace daemian {

std::string_view to_string(UserState state) {
  switch(state){
    case UserState::Active:
      return "Active";
    case UserState::Away:
      return "Away";
  }
  return "Unknown";
}

}
