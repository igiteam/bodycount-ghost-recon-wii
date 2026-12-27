#pragma once

struct ImFont;
struct ImFontAtlas;

namespace bodycount::settings::compare
{
  void AddFonts(ImFontAtlas *atlas);
  // The launcher's font for text of this height.
  ImFont *FontFor(float size);
} // namespace bodycount::settings::compare
