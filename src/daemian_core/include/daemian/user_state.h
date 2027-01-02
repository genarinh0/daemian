#pragma once
#include <string_view>

namespace daemian {

enum class UserState {
  Active,
  Away
};

std::string_view to_string(UserState state);

}
