#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include <rex/graphics/native/scene_history.h>
#include <rex/graphics/title_scene.h>

#include "../../guest_memory.h"

namespace bodycount::engine::camera
{
  namespace math = rex::graphics::native::scene;
  using Camera = rex::graphics::title::SceneCamera;
  inline constexpr uint32_t kView = 352, kWorld = 416, kProjection = 480, kViewProjection = 608;
  inline constexpr uint32_t kPerspective = 1012, kCameraBytes = 1016;

  // EGO uses row vectors. The SDK's matrices use column vectors.
  inline math::Matrix ReadMatrix(const uint8_t *bytes)
  {
    math::Matrix matrix{};
    for (size_t y = 0; y < 4; ++y)
      for (size_t x = 0; x < 4; ++x)
        matrix[y * 4 + x] = guest::LoadF32(bytes, uint32_t(x * 4 + y) * 4);
    return matrix;
  }

  struct Sample
  {
    Camera matrices;
    std::array<double, 3> eye{};
  };

  inline bool Read(const uint8_t *bytes, Sample &sample)
  {
    if (!bytes[kPerspective])
      return false;
    const auto view = ReadMatrix(bytes + kView);
    const auto world = ReadMatrix(bytes + kWorld);
    const auto projection = ReadMatrix(bytes + kProjection);
    const auto pv = ReadMatrix(bytes + kViewProjection);
    for (const auto &matrix : {view, world, projection, pv})
      if (!std::ranges::all_of(matrix, [](float v) { return std::isfinite(v); }))
        return false;
    for (size_t y = 0; y < 3; ++y)
      for (size_t x = 0; x < 3; ++x)
      {
        double dot = 0;
        for (size_t k = 0; k < 3; ++k)
          dot += double(view[y * 4 + k]) * view[x * 4 + k];
        if (std::abs(dot - (y == x ? 1.0 : 0.0)) > 0.002)
          return false;
      }
    if (std::abs(view[12]) + std::abs(view[13]) + std::abs(view[14]) + std::abs(view[15] - 1) >
            1e-5 ||
        std::abs(projection[15]) > 1e-5)
      return false;
    std::copy_n(view.begin(), 12, sample.matrices.view.begin());
    sample.matrices.projection = projection;
    sample.matrices.view_projection = pv;
    math::View facts;
    facts.projection = projection;
    facts.depth_range = {0, 1};
    facts.ndc_scale = {1, 1, 1};
    if (!math::CameraConsistent(sample.matrices.view, projection, pv) ||
        !math::DeriveCamera(facts).valid)
      return false;
    math::DoubleMatrix inverse;
    if (!math::InvertDouble(view, inverse))
      return false;
    for (size_t i = 0; i < 3; ++i)
    {
      sample.eye[i] = inverse[i * 4 + 3];
      if (std::abs(sample.eye[i] - world[i * 4 + 3]) >
          0.001 * std::max(1.0, std::abs(sample.eye[i])))
        return false;
    }
    return true;
  }

  inline bool Close(std::span<const float> a, std::span<const float> b)
  {
    for (size_t i = 0; i < a.size(); ++i)
      if (!std::isfinite(a[i]) || std::abs(a[i] - b[i]) > 1e-5 * std::max(1.f, std::abs(b[i])))
        return false;
    return true;
  }

  // The world shaders upload the camera's view at c0-c3 (some at c4-c7)
  // and its projection separately. Several effects upload VP at c4-c7.
  // A directly matching camera is needed; object-to-view transforms alone
  // cannot identify the world camera. The culling camera is copied by value.
  inline bool MatchesDraw(const uint8_t *constants, const Sample &sample)
  {
    const auto first = ReadMatrix(constants);
    const auto second = ReadMatrix(constants + 64);
    if (Close(second, sample.matrices.view_projection))
      return true;
    if (!Close(std::span(first).first<12>(), sample.matrices.view) &&
        !Close(std::span(second).first<12>(), sample.matrices.view))
      return false;
    for (uint32_t reg : {4u, 7u, 8u, 16u, 36u, 38u, 106u})
      if (Close(ReadMatrix(constants + reg * 16), sample.matrices.projection))
        return true;
    return false;
  }
} // namespace bodycount::engine::camera
