#include <rex/cvar.h>
#include <rex/hook.h>

#include "../fov/weapon_fov.h"
#include "../guest_memory.h"
#include "engine/scene_probe.h"

REXCVAR_DEFINE_DOUBLE(bodycount_draw_distance, 2.0, "Graphics",
                      "How far away objects are drawn and keep their detailed models, times the "
                      "original distance (1 = original)")
    .range(1.0, 8.0)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_8268AFD0);

namespace
{
  // The view as the culling job reads it.
  constexpr uint32_t kSizeScale = 384; // float4, one value in all four

  // The caller that describes the player's camera.
  constexpr uint32_t kSceneCameraReturn = 0x82C6B408;
} // namespace

// Describes a view (the camera, a shadow map) for the culling job; r3 = the description.
REX_HOOK_RAW(sub_8268AFD0)
{
  bodycount::engine::scene::OnCamera(ctx.r4.u32, uint32_t(ctx.lr));
  if (uint32_t(ctx.lr) == kSceneCameraReturn)
  {
    bodycount::fov::OnSceneCamera(base, ctx.r4.u32);
  }
  const uint32_t scale = ctx.r3.u32 + kSizeScale;
  __imp__sub_8268AFD0(ctx, base);
  const float distance = float(REXCVAR_GET(bodycount_draw_distance));
  for (uint32_t i = 0; i < 4; ++i)
  {
    const uint32_t lane = scale + i * 4;
    bodycount::guest::StoreF32(base, lane, bodycount::guest::LoadF32(base, lane) / distance);
  }
}
