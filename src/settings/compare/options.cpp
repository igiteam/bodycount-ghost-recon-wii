#include "options.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <string_view>

#include <rex/cvar.h>

namespace bodycount::settings::compare
{
  namespace
  {
    // Live settings that change the game's own picture. The sharpening and scaling of
    // present_effect comes after it and isn't in a captured frame.
    constexpr std::string_view kKeys[] = {"anisotropic_override", "bodycount_draw_distance"};

    // The far end of the list shows the most.
    size_t Opposite(const Option &option)
    {
      const size_t last = option.choices.size() - 1;
      return option.before == last ? 0 : last;
    }

    std::optional<Option> MakeOption(const Entry &entry, size_t index)
    {
      Option option{index, entry.row.key, entry.row.label, entry.row.choices, 0, entry.ChoiceIndex()};
      for (auto &choice : option.choices)
        choice.value = CvarValue(choice.value);
      const auto live = rex::cvar::GetFlagByName(option.key);
      const auto before = std::ranges::find_if(option.choices, [&](const auto &choice)
                                               { return rex::launcher::SameValue(choice.value, live); });
      if (before == option.choices.end())
        return std::nullopt;
      option.before = size_t(before - option.choices.begin());
      if (option.after == option.before || option.after == option.choices.size())
        option.after = Opposite(option);
      return option;
    }
  } // namespace

  void Option::StepAfter(int direction)
  {
    const size_t count = choices.size();
    do
      after = (after + count + direction) % count;
    while (after == before);
  }

  std::vector<Option> FindOptions(const Session &session)
  {
    std::vector<Option> options;
    for (const size_t index : session.Page("Graphics"))
    {
      const Entry &entry = session.At(index);
      if (std::ranges::find(kKeys, entry.row.key) == std::end(kKeys) || entry.Restart() ||
          !session.LockReason(entry).empty())
        continue;
      if (auto option = MakeOption(entry, index))
        options.push_back(std::move(*option));
    }
    return options;
  }
} // namespace bodycount::settings::compare
