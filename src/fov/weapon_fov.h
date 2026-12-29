#pragma once

#include <cstdint>

namespace bodycount::fov
{
  // How much larger the player's hands and gun are drawn than the world around them.
  float WeaponMagnification();

  // The scene's camera is ready: must run before anything is drawn with it.
  void OnSceneCamera(uint8_t *base, uint32_t camera);
} // namespace bodycount::fov
