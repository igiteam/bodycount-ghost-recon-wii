#include "viewer.h"

#include <utility>

#include <imgui.h>

#include <rex/input/input_system.h>
#include <rex/runtime.h>
#include <rex/ui/window.h>

#include "layout.h"
#include "painter.h"

namespace bodycount::settings::compare
{
  Viewer::Viewer(rex::ui::ImGuiDrawer *drawer, rex::ui::ImmediateDrawer &textures, Shared &shared,
                 std::function<bool()> other_overlay)
      : ImGuiDialog(drawer), shared_(shared), other_overlay_(std::move(other_overlay)),
        preview_(textures, shared.frames)
  {
    // The base class added the dialog before IsActive was this one's.
    drawer->RequestActivityUpdate();
  }

  Viewer::~Viewer()
  {
    if (IsActive())
      Finish();
  }

  bool Viewer::Begin(std::vector<Option> options, size_t first)
  {
    auto *runtime = rex::Runtime::instance();
    input_ = runtime ? dynamic_cast<rex::input::InputSystem *>(runtime->input_system()) : nullptr;
    if (!input_)
      return false;
    input_->AddUIInputBlocker();
    options_ = std::move(options);
    current_ = first;
    controls_ = {};
    preview_.Start(Current());
    shared_.active = true;
    imgui_drawer()->RequestActivityUpdate();
    return true;
  }

  void Viewer::Finish(std::optional<size_t> choice)
  {
    preview_.Stop();
    if (choice)
      shared_.result = Result{Current().entry, *choice};
    std::exchange(input_, nullptr)->RemoveUIInputBlocker();
    // Last: the game's thread may open the viewer again.
    shared_.active = false;
  }

  void Viewer::ChangeSetting(int direction)
  {
    current_ = (current_ + options_.size() + direction) % options_.size();
    preview_.Start(Current());
  }

  void Viewer::ChangeValue(int direction)
  {
    Current().StepAfter(direction);
    preview_.ChangeAfter(Current());
  }

  bool Viewer::Perform(Action action)
  {
    if (!IsEnabled(action, Current(), preview_))
      return true;
    switch (action)
    {
    case Action::kNone:
      break;
    case Action::kBack:
      Finish();
      return false;
    case Action::kUseBefore:
      Finish(Current().before);
      return false;
    case Action::kKeepAfter:
      Finish(Current().after);
      return false;
    case Action::kPreviousSetting:
      ChangeSetting(-1);
      break;
    case Action::kNextSetting:
      ChangeSetting(1);
      break;
    case Action::kPreviousValue:
      ChangeValue(-1);
      break;
    case Action::kNextValue:
      ChangeValue(1);
      break;
    }
    return true;
  }

  uint32_t Viewer::PadButtons() const
  {
    rex::input::X_INPUT_STATE state{};
    if (!input_->window() || !input_->window()->HasFocus() || input_->GetPadStateForUI(&state))
      return 0;
    return state.gamepad.buttons;
  }

  void Viewer::OnDraw(ImGuiIO &)
  {
    if (!IsActive())
      return;
    const auto *viewport = ImGui::GetMainViewport();
    if (other_overlay_() || viewport->Size.x <= 0 || viewport->Size.y <= 0)
    {
      Finish();
      return;
    }
    const Layout layout(viewport->Pos, viewport->Size);
    // Before anything is drawn: both free pictures the draw list would still use.
    if (!Perform(controls_.Read(layout, PadButtons())))
      return;
    preview_.Update();
    Painter(layout, Current(), preview_, controls_).Draw();
  }
} // namespace bodycount::settings::compare
