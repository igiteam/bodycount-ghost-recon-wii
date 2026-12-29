#include "scene_probe.h"

#include <rex/hook.h>

REX_EXTERN(__imp__sub_822DF980); // DrawVertices
REX_EXTERN(__imp__sub_822DFD98); // DrawIndexedVertices
REX_EXTERN(__imp__sub_822DF340); // EndVertices (UP)
REX_EXTERN(__imp__sub_822D0A70); // Resolve, including title wrappers
REX_EXTERN(__imp__sub_822E2050); // Swap

namespace scene = bodycount::engine::scene;

#define BODYCOUNT_SCENE_DRAW(symbol)                                                               \
  REX_HOOK_RAW(symbol)                                                                             \
  {                                                                                                \
    const uint32_t device = ctx.r3.u32;                                                            \
    __imp__##symbol(ctx, base);                                                                    \
    if (scene::Active())                                                                           \
      scene::AfterDraw(device);                                                                    \
  }
BODYCOUNT_SCENE_DRAW(sub_822DF980)
BODYCOUNT_SCENE_DRAW(sub_822DFD98)
BODYCOUNT_SCENE_DRAW(sub_822DF340)
#undef BODYCOUNT_SCENE_DRAW

REX_HOOK_RAW(sub_822D0A70)
{
  const uint32_t device = ctx.r3.u32;
  const bool active = scene::Active();
  if (active)
    scene::BeforeResolve(device, ctx.r4.u32);
  __imp__sub_822D0A70(ctx, base);
  if (active)
    scene::AfterResolve(device);
}

REX_HOOK_RAW(sub_822E2050)
{
  const uint32_t device = ctx.r3.u32;
  if (scene::Active())
    scene::BeforeSwap(device);
  __imp__sub_822E2050(ctx, base);
  if (scene::Enabled())
    scene::AfterSwap(device);
}
