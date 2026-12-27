#include <rex/cvar.h>
#include <rex/hook.h>

REXCVAR_DEFINE_BOOL(bodycount_hide_pickup_icons, false, "Gameplay",
                    "Hide the icons of ammo and weapon caches in the world")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_821C9958);
REX_EXTERN(__imp__sub_822AEC48);

// Each queues one kind of icon for the frame; picking up does not depend on it.
REX_HOOK_RAW(sub_821C9958) // ammo
{
  if (!REXCVAR_GET(bodycount_hide_pickup_icons))
  {
    __imp__sub_821C9958(ctx, base);
  }
}

REX_HOOK_RAW(sub_822AEC48) // weapon caches
{
  if (!REXCVAR_GET(bodycount_hide_pickup_icons))
  {
    __imp__sub_822AEC48(ctx, base);
  }
}
