#include <rex/graphics/title_shader.h>

#include "engine/scene_probe.h"

REX_EXTERN(__imp__sub_822D2B78);
REX_EXTERN(__imp__sub_822D2F30);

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
