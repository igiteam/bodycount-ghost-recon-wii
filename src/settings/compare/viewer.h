#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include <rex/ui/imgui_dialog.h>

#include "compare.h"
#include "controls.h"
#include "options.h"
#include "preview.h"

namespace rex::input
{
  class InputSystem;
}

namespace bodycount::settings::compare
{
  // Between the game's threads and the UI's. While active, the rest is the viewer's.
  struct Shared
  {
    std::atomic<bool> active{false};
    std::atomic<uint64_t> frames{0};
    std::optional<Result> result;
  };

  class Viewer final : public rex::ui::ImGuiDialog
  {
  public:
    Viewer(rex::ui::ImGuiDrawer *drawer, rex::ui::ImmediateDrawer &textures, Shared &shared,
           std::function<bool()> other_overlay);
    ~Viewer() override;

    // On the game's thread, while not active.
    bool Begin(std::vector<Option> options, size_t first);

    bool IsActive() const override { return shared_.active; }
    bool WantsContinuousRepaint() const override { return IsActive(); }

  protected:
    void OnDraw(ImGuiIO &io) override;

  private:
    // False when the viewer was closed.
    bool Perform(Action action);
    void ChangeSetting(int direction);
    void ChangeValue(int direction);
    void Finish(std::optional<size_t> choice = std::nullopt);
    uint32_t PadButtons() const;

    Option &Current() { return options_[current_]; }

    Shared &shared_;
    std::function<bool()> other_overlay_;
    rex::input::InputSystem *input_ = nullptr;
    std::vector<Option> options_;
    size_t current_ = 0;
    Preview preview_;
    Controls controls_;
  };
} // namespace bodycount::settings::compare
