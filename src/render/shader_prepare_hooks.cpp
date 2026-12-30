#include <rex/graphics/title_shader.h>

#include "engine/scene_probe.h"
#include "guest_memory.h"

REX_EXTERN(__imp__sub_822D2B78);
REX_EXTERN(__imp__sub_822D2F30);
REX_EXTERN(__imp__sub_82BC80C0);

REX_HOOK_RAW(sub_822D2F30)
{
  rex::graphics::title::OnShaderInitialized(false, ctx.r3.u32, ctx.r4.u32);
  __imp__sub_822D2F30(ctx, base);
}

REX_HOOK_RAW(sub_822D2B78)
{
  rex::graphics::title::OnShaderInitialized(true, ctx.r3.u32, ctx.r4.u32);
  bodycount::engine::scene::OnShader(true, ctx.r3.u32, ctx.r4.u32);
  __imp__sub_822D2B78(ctx, base);
}

// The level loader's update(loader), each frame of the loading screen: whether it is done. Not
// before the shaders of the level are compiled, unless the load is being given up.
REX_HOOK_RAW(sub_82BC80C0)
{
  constexpr uint32_t kState = 48, kDone = 7;
  constexpr uint32_t kGivenUp = 0x832B4E3A;
  const uint32_t loader = ctx.r3.u32;
  __imp__sub_82BC80C0(ctx, base);
  if (ctx.r3.u8 && bodycount::guest::LoadU32(base, loader + kState) == kDone &&
      !base[kGivenUp] &&
      rex::graphics::title::HoldLoadingForShaders())
    ctx.r3.u64 = 0;
}
