#include <rex/hook.h>

#include "compare.h"

REX_EXTERN(__imp__sub_82D64E28);

// Draws the menus and the HUD, once a frame. They would cover the game in both pictures.
REX_HOOK_RAW(sub_82D64E28)
{
  if (bodycount::settings::compare::Active())
  {
    bodycount::settings::compare::CountFrame();
    return;
  }
  __imp__sub_82D64E28(ctx, base);
}
