#pragma once

#include <string>

#include <imgui.h>

#include "controls.h"
#include "layout.h"
#include "options.h"
#include "preview.h"

namespace bodycount::settings::compare
{
  bool IsEnabled(Action action, const Option &option, const Preview &preview);

  // Draws one frame of the viewer.
  class Painter
  {
  public:
    Painter(const Layout &layout, const Option &option, const Preview &preview,
            const Controls &controls);

    void Draw() const;

  private:
    void DrawPicture(const Picture &picture, float from, float to) const;
    void DrawDivider(float x) const;
    void DrawMessage() const;
    void DrawHeader() const;
    void DrawFooter() const;
    void DrawButton(const Button &button) const;
    // Shrinks the text to `room`, a part of the window's width.
    void Text(float center, float y, float room, ImU32 color, const std::string &text) const;

    const Layout &layout_;
    const Option &option_;
    const Preview &preview_;
    const Controls &controls_;
    ImDrawList &draw_;
  };
} // namespace bodycount::settings::compare
