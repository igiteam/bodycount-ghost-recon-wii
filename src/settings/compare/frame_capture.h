#pragma once

#include <memory>

#include <rex/ui/immediate_drawer.h>

namespace bodycount::settings::compare
{
  using Picture = std::unique_ptr<rex::ui::ImmediateTexture>;

  // The last frame of the game, null when there is none.
  Picture CaptureFrame(rex::ui::ImmediateDrawer &drawer);
} // namespace bodycount::settings::compare
