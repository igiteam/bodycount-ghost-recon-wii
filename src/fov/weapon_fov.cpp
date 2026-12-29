#include <optional>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>

#include "../guest_memory.h"
#include "../render/engine/device_layout.h"
#include "fov.h"
#include "viewmodel.h"
#include "weapon_effects.h"
#include "weapon_fov.h"

REXCVAR_DECLARE(double, bodycount_fov_scale);
REXCVAR_DEFINE_DOUBLE(bodycount_weapon_fov_scale, 1.0, "Gameplay",
                      "Field of view of the player's hands and gun, whatever the camera's is: "
                      "view width and height times this (1 = original)")
    .range(bodycount::fov::kScaleMin, bodycount::fov::kScaleMax)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_826DDD00);
REX_EXTERN(__imp__sub_826E46E0);
REX_EXTERN(__imp__sub_824BE5F0);

namespace
{
  namespace engine = bodycount::engine;
  namespace guest = bodycount::guest;
  namespace viewmodel = bodycount::fov::viewmodel;

  constexpr uint32_t kContextDevice = 20;
  constexpr uint32_t kConstantCount = 256;
  constexpr uint32_t kConstantBytes = 16;

  thread_local bool t_drawing_viewmodel = false;

  // The device sends changed constants before a draw, four registers to a bit.
  void MarkChanged(uint8_t *device, uint32_t constant)
  {
    const uint64_t bit = uint64_t(1) << (63 - constant / 4);
    rex::memory::store_and_swap<uint64_t>(device,
                                          rex::memory::load_and_swap<uint64_t>(device) | bit);
  }

  // Shaders keep the projection in different constants, some of them twice.
  class ScaledProjections
  {
  public:
    ScaledProjections(uint8_t *device, float scale) : device_(device)
    {
      for (uint32_t first = 0; first + 4 <= kConstantCount; ++first)
      {
        if (viewmodel::IsSceneProjection(Constant(first)))
        {
          Scale(first, 0, scale);     // width
          Scale(first + 1, 4, scale); // height
          first += 3;
        }
      }
    }

    ~ScaledProjections()
    {
      for (const Change &change : changes_)
      {
        guest::StoreU32(Constant(change.constant), change.offset, change.original);
        MarkChanged(device_, change.constant);
      }
    }

    ScaledProjections(const ScaledProjections &) = delete;
    ScaledProjections &operator=(const ScaledProjections &) = delete;

  private:
    struct Change
    {
      uint32_t constant;
      uint32_t offset;
      uint32_t original;
    };

    uint8_t *Constant(uint32_t index) const
    {
      return device_ + engine::kConstants + index * kConstantBytes;
    }

    void Scale(uint32_t constant, uint32_t offset, float scale)
    {
      uint8_t *bytes = Constant(constant);
      changes_.push_back({constant, offset, guest::LoadU32(bytes, offset)});
      guest::StoreF32(bytes, offset, guest::LoadF32(bytes, offset) * scale);
      MarkChanged(device_, constant);
    }

    uint8_t *device_;
    std::vector<Change> changes_;
  };
} // namespace

namespace bodycount::fov
{
  float WeaponMagnification()
  {
    return float(REXCVAR_GET(bodycount_fov_scale) / REXCVAR_GET(bodycount_weapon_fov_scale));
  }

  void OnSceneCamera(uint8_t *base, uint32_t camera)
  {
    if (viewmodel::OnCamera(base, camera))
    {
      weapon_effects::Update(base);
    }
  }
} // namespace bodycount::fov

// Sets an instance's place for the next draws; r4 = its world matrix.
REX_HOOK_RAW(sub_826DDD00)
{
  t_drawing_viewmodel =
      bodycount::fov::WeaponMagnification() != 1.0f && viewmodel::IsPart(base + ctx.r4.u32);
  __imp__sub_826DDD00(ctx, base);
}

// Binds a material: what is drawn next may have no place of its own.
REX_HOOK_RAW(sub_826E46E0)
{
  t_drawing_viewmodel = false;
  __imp__sub_826E46E0(ctx, base);
}

// Draws a mesh; r3 = the graphics context.
REX_HOOK_RAW(sub_824BE5F0)
{
  std::optional<ScaledProjections> scaled;
  if (t_drawing_viewmodel)
  {
    scaled.emplace(base + guest::LoadU32(base, ctx.r3.u32 + kContextDevice),
                   bodycount::fov::WeaponMagnification());
  }
  __imp__sub_824BE5F0(ctx, base);
}
