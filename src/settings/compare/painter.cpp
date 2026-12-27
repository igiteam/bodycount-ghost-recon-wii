#include "painter.h"

#include <algorithm>
#include <cfloat>

#include <fmt/format.h>

#include "fonts.h"

namespace bodycount::settings::compare
{
  namespace
  {
    // [theme] of launcher/launcher.toml.
    constexpr ImU32 kBackground = IM_COL32(6, 13, 14, 255);
    constexpr ImU32 kBar = IM_COL32(9, 18, 20, 245);
    constexpr ImU32 kPanel = IM_COL32(20, 38, 42, 240);
    constexpr ImU32 kPanelHot = IM_COL32(38, 71, 78, 255);
    constexpr ImU32 kText = IM_COL32(234, 246, 245, 255);
    constexpr ImU32 kDim = IM_COL32(152, 180, 181, 160);
    constexpr ImU32 kOrange = IM_COL32(255, 166, 71, 255);
    constexpr ImU32 kTeal = IM_COL32(79, 214, 198, 255);

    constexpr const char *kKeyboardHints =
        "Drag to slide    Up/Down setting    Q/E value    R before    Enter after    Esc back";
    constexpr const char *kPadHints =
        "Left/Right slide    Up/Down setting    LB/RB value    X before    A after    B back";

    bool ChangesValue(Action action)
    {
      return action == Action::kPreviousValue || action == Action::kNextValue;
    }

    ImU32 ButtonColor(Action action)
    {
      if (ChangesValue(action) || action == Action::kKeepAfter)
        return kOrange;
      return action == Action::kUseBefore ? kText : kTeal;
    }
  } // namespace

  bool IsEnabled(Action action, const Option &option, const Preview &preview)
  {
    if (ChangesValue(action))
      return option.ManyValues() && preview.Before();
    if (action == Action::kUseBefore || action == Action::kKeepAfter)
      return preview.Ready();
    return true;
  }

  Painter::Painter(const Layout &layout, const Option &option, const Preview &preview,
                   const Controls &controls)
      : layout_(layout), option_(option), preview_(preview), controls_(controls),
        draw_(*ImGui::GetForegroundDrawList())
  {
  }

  void Painter::Draw() const
  {
    draw_.AddRectFilled(layout_.origin, layout_.End(), kBackground);
    const float left = layout_.picture_min.x, right = layout_.picture_max.x;
    if (preview_.Ready())
    {
      const float edge = left + (right - left) * controls_.Split();
      DrawPicture(preview_.Before(), left, edge);
      DrawPicture(preview_.After(), edge, right);
      DrawDivider(edge);
    }
    else
    {
      DrawPicture(preview_.Before(), left, right);
      DrawMessage();
    }
    DrawHeader();
    DrawFooter();
  }

  void Painter::DrawPicture(const Picture &picture, float from, float to) const
  {
    if (!picture || from >= to)
      return;
    draw_.PushClipRect({from, layout_.picture_min.y}, {to, layout_.picture_max.y}, true);
    draw_.AddImage(reinterpret_cast<ImTextureID>(picture.get()), layout_.picture_min,
                   layout_.picture_max);
    draw_.PopClipRect();
  }

  void Painter::DrawDivider(float x) const
  {
    const float scale = layout_.scale;
    draw_.AddLine({x, layout_.top}, {x, layout_.bottom}, kTeal, std::max(1.0f, 2 * scale));

    const float radius = 16 * scale;
    const float margin = radius + scale;
    const ImVec2 grip{std::clamp(x, layout_.picture_min.x + margin, layout_.picture_max.x - margin),
                      (layout_.top + layout_.bottom) / 2};
    draw_.AddCircleFilled(grip, radius, kBar);
    draw_.AddCircle(grip, radius, kTeal, 32, scale);
    for (const float side : {-scale, scale})
      draw_.AddTriangleFilled({grip.x + side * 10, grip.y}, {grip.x + side * 3, grip.y - 5 * scale},
                              {grip.x + side * 3, grip.y + 5 * scale}, kTeal);
  }

  void Painter::DrawMessage() const
  {
    const float middle = layout_.origin.y + layout_.size.y / 2;
    const float half = 24 * layout_.scale;
    draw_.AddRectFilled({layout_.origin.x, middle - half}, {layout_.X(1), middle + half}, kBar);
    Text(0.5f, middle, 0.95f, kOrange, preview_.Message());
  }

  void Painter::DrawHeader() const
  {
    draw_.AddRectFilled(layout_.origin, {layout_.X(1), layout_.top}, kBar);
    const float y = (layout_.origin.y + layout_.top) / 2;
    Text(0.21f, y, 0.4f, kText, "Before   " + option_.choices[option_.before].label);
    Text(0.5f, y, 0.14f, kTeal, fmt::format("{:.0f}%", controls_.Split() * 100));
    Text(0.79f, y, 0.4f, kOrange, "After   " + option_.choices[option_.after].label);
  }

  void Painter::DrawFooter() const
  {
    draw_.AddRectFilled({layout_.origin.x, layout_.bottom}, layout_.End(), kBar);
    for (const Button &button : kButtons)
    {
      if (option_.ManyValues() || !ChangesValue(button.action))
        DrawButton(button);
    }
    const float y = layout_.bottom + layout_.button_height / 2;
    Text(0.15f, y, 0.19f, kTeal, option_.label);
    Text(0.425f, y, 0.14f, kOrange, option_.choices[option_.after].label);
    Text(0.5f, layout_.bottom + 56 * layout_.scale, 0.96f, kText,
         controls_.UsesPad() ? kPadHints : kKeyboardHints);
  }

  void Painter::DrawButton(const Button &button) const
  {
    const auto [from, to] = button.span;
    const bool enabled = IsEnabled(button.action, option_, preview_);
    const bool hot = enabled && controls_.Hovers(layout_, button);
    const float gap = layout_.scale;
    draw_.AddRectFilled({layout_.X(from) + gap, layout_.bottom + gap},
                        {layout_.X(to) - gap, layout_.bottom + layout_.button_height - gap},
                        hot ? kPanelHot : kPanel, 3 * gap);
    Text((from + to) / 2, layout_.bottom + layout_.button_height / 2, to - from - 0.01f,
         enabled ? ButtonColor(button.action) : kDim, button.label);
  }

  void Painter::Text(float center, float y, float room, ImU32 color, const std::string &text) const
  {
    const float full = 20 * layout_.scale;
    const float width = FontFor(full)->CalcTextSizeA(full, FLT_MAX, 0, text.c_str()).x;
    if (width <= 0)
      return;
    const float shrink = std::min(1.0f, room * layout_.size.x / width);
    const float size = full * shrink;
    draw_.AddText(FontFor(size), size, {layout_.X(center) - width * shrink / 2, y - size / 2}, color,
                  text.c_str());
  }
} // namespace bodycount::settings::compare
