#pragma once

#include <cstdint>

// The flashes, smoke and shells of the player's gun. They are drawn with the world, so they are
// given places where the world has what the gun is drawn over.
namespace bodycount::fov::weapon_effects
{
  void Update(uint8_t *base);
} // namespace bodycount::fov::weapon_effects
