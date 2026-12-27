#pragma once

#include <cstddef>
#include <functional>
#include <optional>

namespace rex::ui
{
  class ImGuiDrawer;
  class ImmediateDrawer;
} // namespace rex::ui

namespace bodycount::settings
{
  class Session;
}

namespace bodycount::settings::compare
{
  struct Result
  {
    size_t entry;  // of the session
    size_t choice; // of the entry
  };

  // On the UI thread, while the drawers exist.
  void Attach(rex::ui::ImGuiDrawer *drawer, rex::ui::ImmediateDrawer *textures,
              std::function<bool()> other_overlay);
  void Detach();

  // Shows the paused game with two values of a setting side by side. `entry`: the setting to
  // start with, if it can be compared.
  bool Open(const Session &session, std::optional<size_t> entry);
  bool Active();
  // The value the player settled for, once.
  std::optional<Result> Take();

  // The game has drawn a frame.
  void CountFrame();
} // namespace bodycount::settings::compare
