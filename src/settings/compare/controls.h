#pragma once

#include <climits>
#include <cstdint>

#include <imgui.h>

#include <rex/input/input.h>

#include "layout.h"

namespace bodycount::settings::compare
{
  enum class Action
  {
    kNone,
    kBack,
    kPreviousSetting,
    kNextSetting,
    kPreviousValue,
    kNextValue,
    kUseBefore,
    kKeepAfter,
  };

  struct Button
  {
    Action action;
    Span span;
    const char *label;
    ImGuiKey key;
    uint32_t pad;
  };

  inline constexpr Button kButtons[] = {
      {Action::kPreviousSetting, {0.0f, 0.05f}, "<", ImGuiKey_UpArrow, rex::input::X_INPUT_GAMEPAD_DPAD_UP},
      {Action::kNextSetting, {0.25f, 0.30f}, ">", ImGuiKey_DownArrow, rex::input::X_INPUT_GAMEPAD_DPAD_DOWN},
      {Action::kPreviousValue, {0.30f, 0.35f}, "<", ImGuiKey_Q, rex::input::X_INPUT_GAMEPAD_LEFT_SHOULDER},
      {Action::kNextValue, {0.50f, 0.55f}, ">", ImGuiKey_E, rex::input::X_INPUT_GAMEPAD_RIGHT_SHOULDER},
      {Action::kUseBefore, {0.55f, 0.71f}, "Use before", ImGuiKey_R, rex::input::X_INPUT_GAMEPAD_X},
      {Action::kKeepAfter, {0.71f, 0.86f}, "Keep after", ImGuiKey_Enter, rex::input::X_INPUT_GAMEPAD_A},
      {Action::kBack, {0.86f, 1.0f}, "Back", ImGuiKey_Escape, rex::input::X_INPUT_GAMEPAD_B},
  };

  // Keyboard, mouse and gamepad, and the divider they move.
  class Controls
  {
  public:
    // What was just pressed. `pad`: the gamepad's buttons.
    Action Read(const Layout &layout, uint32_t pad);

    float Split() const { return split_; } // 0..1 from the picture's left edge
    bool Hovers(const Layout &layout, const Button &button) const;
    bool UsesPad() const { return uses_pad_; }

  private:
    void MoveDivider(const Layout &layout);

    float split_ = 0.5f;
    bool dragging_ = false;
    bool uses_pad_ = false;
    // All at first: the press that opened the viewer isn't one for it.
    uint32_t held_ = UINT_MAX;
  };
} // namespace bodycount::settings::compare
