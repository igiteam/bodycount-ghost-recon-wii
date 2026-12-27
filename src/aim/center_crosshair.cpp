#include <numbers>

#include <rex/cvar.h>
#include <rex/ppc/context.h>

REXCVAR_DEFINE_BOOL(bodycount_center_crosshair, true, "Gameplay",
                    "Aim at the middle of the screen; the original aims 7 degrees below it")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

namespace
{
  constexpr double kAimDownAngle = 7.0 * std::numbers::pi / 180.0;
} // namespace

// The shot's pitch from the camera: drop at the hip, raise as the player zooms in.
void BodycountShotPitch(PPCRegister &drop, PPCRegister &raise)
{
  if (REXCVAR_GET(bodycount_center_crosshair))
  {
    drop.f64 = 0.0;
    raise.f64 = 0.0;
  }
}

// The zoomed gun is lowered to meet the shot. What is left keeps each gun's sights on its shot.
void BodycountGunPitch(PPCRegister &lowered, PPCRegister &zoom)
{
  if (REXCVAR_GET(bodycount_center_crosshair))
  {
    lowered.f64 = float(2.0 * lowered.f64 - zoom.f64 * kAimDownAngle);
  }
}

void BodycountCrosshairOffset(PPCRegister &offset)
{
  if (REXCVAR_GET(bodycount_center_crosshair))
  {
    offset.f64 = 0.0;
  }
}
