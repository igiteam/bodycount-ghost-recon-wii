#include "controls.h"

#include <algorithm>

namespace bodycount::settings::compare
{
  Action Controls::Read(const Layout &layout, uint32_t pad)
  {
    const uint32_t pressed = pad & ~held_;
    held_ = pad;
    MoveDivider(layout);

    const auto &io = ImGui::GetIO();
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (pressed)
      uses_pad_ = true;
    else if (clicked || io.MouseDelta.x || io.MouseDelta.y)
      uses_pad_ = false;

    for (const Button &button : kButtons)
    {
      const bool key = ImGui::IsKeyPressed(button.key, false);
      if (key)
        uses_pad_ = false;
      if (key || (pressed & button.pad) || (clicked && Hovers(layout, button)))
        return button.action;
    }
    return ImGui::IsMouseClicked(ImGuiMouseButton_Right) ? Action::kBack : Action::kNone;
  }

  bool Controls::Hovers(const Layout &layout, const Button &button) const
  {
    return !dragging_ && layout.InButton(button.span, ImGui::GetIO().MousePos);
  }

  void Controls::MoveDivider(const Layout &layout)
  {
    constexpr float kSpeed = 0.65f;       // pictures a second
    constexpr float kLongestStep = 0.05f; // after a stall

    const auto &io = ImGui::GetIO();
    const bool over_picture = layout.InPicture(io.MousePos);
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
      dragging_ = over_picture;
    dragging_ = dragging_ && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (dragging_)
      split_ = (io.MousePos.x - layout.picture_min.x) / (layout.picture_max.x - layout.picture_min.x);
    if (over_picture || dragging_)
      ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

    const bool left = ImGui::IsKeyDown(ImGuiKey_LeftArrow) ||
                      (held_ & rex::input::X_INPUT_GAMEPAD_DPAD_LEFT);
    const bool right = ImGui::IsKeyDown(ImGuiKey_RightArrow) ||
                       (held_ & rex::input::X_INPUT_GAMEPAD_DPAD_RIGHT);
    split_ += float(int(right) - int(left)) * std::min(io.DeltaTime, kLongestStep) * kSpeed;
    split_ = std::clamp(split_, 0.0f, 1.0f);
  }
} // namespace bodycount::settings::compare
