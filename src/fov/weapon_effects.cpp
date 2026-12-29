#include <algorithm>
#include <mutex>
#include <vector>

#include <rex/hook.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include "matrix.h"
#include "viewmodel.h"
#include "weapon_effects.h"
#include "weapon_fov.h"

REX_EXTERN(__imp__sub_82B1CAF8);

namespace
{
  namespace fov = bodycount::fov;
  namespace viewmodel = bodycount::fov::viewmodel;

  constexpr uint32_t kWeaponMuzzle = 1408;
  constexpr uint32_t kWeaponChamber = 1472;

  // An effect follows the matrix it was started with for as long as it lives, so the copies stay.
  struct Place
  {
    uint32_t weapon;
    uint32_t matrix;
    uint32_t copy;
  };

  std::mutex g_mutex;
  std::vector<Place> g_places;

  void Copy(uint8_t *base, const Place &place)
  {
    const fov::Matrix world = fov::LoadMatrix(base + place.matrix);
    fov::StoreMatrix(base + place.copy, viewmodel::AsPart(world, fov::WeaponMagnification()));
  }

  // 0 if the matrix isn't of the player's gun.
  uint32_t CopyFor(uint8_t *base, uint32_t matrix)
  {
    for (const uint32_t offset : {kWeaponMuzzle, kWeaponChamber})
    {
      const uint32_t weapon = matrix - offset;
      if (!viewmodel::IsPlayerWeapon(weapon))
      {
        continue;
      }
      std::lock_guard lock(g_mutex);
      auto place = std::ranges::find(g_places, matrix, &Place::matrix);
      if (place == g_places.end())
      {
        const uint32_t copy = rex::system::kernel_memory()->SystemHeapAlloc(sizeof(fov::Matrix));
        if (copy == 0)
        {
          return 0;
        }
        place = g_places.insert(g_places.end(), {weapon, matrix, copy});
      }
      Copy(base, *place);
      return place->copy;
    }
    return 0;
  }
} // namespace

namespace bodycount::fov::weapon_effects
{
  void Update(uint8_t *base)
  {
    std::lock_guard lock(g_mutex);
    for (const Place &place : g_places)
    {
      if (viewmodel::IsPlayerWeapon(place.weapon))
      {
        Copy(base, place);
      }
    }
  }
} // namespace bodycount::fov::weapon_effects

// Starts an effect; r5 = its matrix.
REX_HOOK_RAW(sub_82B1CAF8)
{
  if (fov::WeaponMagnification() != 1.0f)
  {
    if (const uint32_t copy = CopyFor(base, ctx.r5.u32))
    {
      ctx.r5.u64 = copy;
    }
  }
  __imp__sub_82B1CAF8(ctx, base);
}
