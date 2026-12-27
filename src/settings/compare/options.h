#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../session.h"

namespace bodycount::settings::compare
{
  // One setting to compare: the choice the game uses now against another one.
  struct Option
  {
    size_t entry; // of the session
    std::string key;
    std::string label;
    std::vector<rex::launcher::Choice> choices; // the values are the cvar's
    size_t before;
    size_t after;

    bool ManyValues() const { return choices.size() > 2; }
    void StepAfter(int direction);
  };

  std::vector<Option> FindOptions(const Session &session);
} // namespace bodycount::settings::compare
