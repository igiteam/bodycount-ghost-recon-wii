#pragma once

#include <array>
#include <cmath>
#include <cstdint>

#include "../../guest_memory.h"

namespace bodycount::engine
{
  // XDK layout verified against DrawVertices (822DF980), SetVertexShader
  // (822D3170), Resolve (822D0A70) and the ring segment helper (822E4158).
  inline constexpr uint32_t kRingCursor = 48, kRingSafeEnd = 56;
  inline constexpr uint32_t kConstants = 1920;
  inline constexpr uint32_t kSurface = 10368, kColor = 10372, kDepth = 10376;
  inline constexpr uint32_t kDepthControl = 10548, kTiling = 11068;
  inline constexpr uint32_t kViewport = 12896, kPixelShader = 12940, kVertexShader = 12944;
  inline constexpr uint32_t kRecording = 13472, kDeviceBytes = kRecording + 4;
  inline constexpr uint32_t kSceneWidth = 1024, kSceneHeight = 720;
  inline constexpr uint32_t kFrameWidth = 1280, kFrameHeight = 720;

  struct DeviceState
  {
    uint32_t surface, color, depth, depth_control, ps, vs;
    bool annotatable;
    std::array<float, 6> viewport;

    bool MainView() const
    {
      return annotatable && viewport[0] == 0 && viewport[1] == 0 && viewport[2] == kSceneWidth &&
             viewport[3] == kSceneHeight && viewport[4] == 0 && viewport[5] == 1;
    }
    bool FullFrame() const
    {
      return annotatable && viewport[0] == 0 && viewport[1] == 0 && viewport[2] == kFrameWidth &&
             viewport[3] == kFrameHeight;
    }
    bool SameTargets(const DeviceState &other) const
    {
      return surface == other.surface && color == other.color && depth == other.depth;
    }
  };

  inline DeviceState Snapshot(const uint8_t *device)
  {
    auto load = [&](uint32_t offset) { return guest::LoadU32(device, offset); };
    DeviceState state{load(kSurface),
                      load(kColor),
                      load(kDepth),
                      load(kDepthControl),
                      load(kPixelShader),
                      load(kVertexShader),
                      !(device[kTiling] & 0x7Fu) && !load(kRecording),
                      {}};
    for (size_t i = 0; i < state.viewport.size(); ++i)
      state.viewport[i] = guest::LoadF32(device, kViewport + uint32_t(i) * 4);
    return state;
  }
} // namespace bodycount::engine
