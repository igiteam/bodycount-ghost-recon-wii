#pragma once

#include <cstdint>

#include "matrix.h"

// The player's hands and guns in the last few frames.
namespace bodycount::fov::viewmodel
{
  // Must run once a frame, when the objects are in their final places: the guns still move
  // after their own update. False while the game is paused.
  bool OnCamera(const uint8_t *base, uint32_t camera);

  bool IsPart(const uint8_t *world_matrix);

  // The scene camera's projection, given as the shader constants hold it.
  bool IsSceneProjection(const uint8_t *projection);

  bool IsPlayerWeapon(uint32_t weapon);

  // Where something drawn with the world must be to look like a part of the gun, which is drawn
  // this much larger.
  Matrix AsPart(const Matrix &world, float magnification);
} // namespace bodycount::fov::viewmodel
