#include "engine.h"
#include "scene_probe.h"

#include <array>
#include <chrono>
#include <filesystem>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/runtime.h>

#include "../../guest_memory.h"

REXCVAR_DEFINE_STRING(bodycount_engine_report_dir, "", "Render/Engine",
                      "Scene diagnostics parent folder. Empty: no files.")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace bodycount::engine
{
  namespace
  {
    // The title image is checked by the SDK. These signatures also guard the
    // producer if that check is explicitly disabled for a different XEX.
    bool HookProloguesMatch(rex::memory::Memory &memory)
    {
      struct Entry
      {
        uint32_t address;
        std::array<uint32_t, 3> words;
      };
      constexpr Entry entries[] = {
          {0x822DF980, {0x7D8802A6, 0x484B0381, 0x9421FF60}}, // DrawVertices
          {0x822DFD98, {0x7D8802A6, 0x484AFF51, 0x9421FF30}}, // DrawIndexedVertices
          {0x822DF340, {0x81633594, 0x91630030, 0x4E800020}}, // EndVertices
          {0x822D0A70, {0x7D8802A6, 0x484BF26D, 0xDBE1FF60}}, // Resolve
          {0x822E2050, {0x7D8802A6, 0x484ADC9D, 0x9421FDE0}}, // Swap
          {0x8268AFD0, {0x7D8802A6, 0x48104D41, 0x9421FF80}}, // culling camera
          {0x822D2B78, {0x39600000, 0x39400007, 0xF9630000}}, // InitializePixelShader
      };
      for (const auto &entry : entries)
      {
        if (memory.QueryRangeAccess(entry.address, 12) == rex::memory::PageAccess::kNoAccess)
        {
          REXLOG_ERROR("Bodycount engine: hook {:08X} unavailable", entry.address);
          return false;
        }
        const auto *bytes = memory.TranslateVirtual<const uint8_t *>(entry.address);
        for (size_t i = 0; i < entry.words.size(); ++i)
          if (guest::LoadU32(bytes, uint32_t(i) * 4) != entry.words[i])
          {
            REXLOG_ERROR("Bodycount engine: hook {:08X} signature mismatch", entry.address);
            return false;
          }
      }
      return true;
    }
  } // namespace

  void Initialize()
  {
    auto *runtime = rex::Runtime::instance();
    if (!runtime || !runtime->memory() || !HookProloguesMatch(*runtime->memory()))
      return;
    // The SDK validates the title's XEX against the generated image before setup.
    std::filesystem::path directory;
    if (const auto parent = REXCVAR_GET(bodycount_engine_report_dir); !parent.empty())
    {
      directory =
          std::filesystem::path(parent) /
          ("scene-" + std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::system_clock::now().time_since_epoch())
                                         .count()));
      std::error_code error;
      std::filesystem::create_directories(directory, error);
      if (error)
      {
        REXLOG_ERROR("Bodycount engine: cannot create scene report: {}", error.message());
        directory.clear();
      }
    }
    scene::Initialize(*runtime, directory);
  }

  void Shutdown()
  {
    scene::Shutdown();
  }
} // namespace bodycount::engine
