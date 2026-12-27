#include "fonts.h"

#include <filesystem>
#include <iterator>

#include <imgui.h>

#include <rex/filesystem.h>
#include <rex/logging.h>

namespace bodycount::settings::compare
{
  namespace
  {
    // The atlas is built once and scaled text blurs: one font for each range of window sizes.
    constexpr float kSizes[] = {24.0f, 48.0f, 96.0f};
    ImFont *g_fonts[std::size(kSizes)] = {};
  } // namespace

  void AddFonts(ImFontAtlas *atlas)
  {
    const auto file = rex::filesystem::GetExecutableFolder() / "launcher/fonts/ChakraPetch-Bold.ttf";
    const auto path = rex::path_to_utf8(file);
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error))
    {
      REXLOG_WARN("Compare graphics: no {}, the overlay's font is used", path);
      return;
    }
    for (size_t index = 0; index < std::size(kSizes); ++index)
      g_fonts[index] = atlas->AddFontFromFileTTF(path.c_str(), kSizes[index]);
  }

  ImFont *FontFor(float size)
  {
    size_t index = 0;
    while (index + 1 < std::size(kSizes) && size > kSizes[index])
      ++index;
    return g_fonts[index] ? g_fonts[index] : ImGui::GetFont();
  }
} // namespace bodycount::settings::compare
