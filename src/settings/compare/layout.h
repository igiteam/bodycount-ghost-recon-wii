#pragma once

#include <imgui.h>

namespace bodycount::settings::compare
{
  // A button's place in the bar, in parts of its width.
  struct Span
  {
    float from, to;
  };

  struct Layout
  {
    // `area`: the window.
    Layout(ImVec2 origin, ImVec2 area);

    float X(float part) const { return origin.x + size.x * part; }
    ImVec2 End() const { return {origin.x + size.x, origin.y + size.y}; }
    bool InPicture(ImVec2 point) const;
    bool InButton(const Span &span, ImVec2 point) const;

    ImVec2 origin, size;
    float scale;
    float top, bottom; // of what the two bars leave free
    float button_height;
    ImVec2 picture_min, picture_max;
  };
} // namespace bodycount::settings::compare
