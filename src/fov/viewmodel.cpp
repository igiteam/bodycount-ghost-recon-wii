#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <vector>

#include <rex/hook.h>

#include "../guest_memory.h"
#include "viewmodel.h"

REX_EXTERN(__imp__sub_82B86858);
REX_EXTERN(__imp__sub_82C55740);

namespace
{
  namespace guest = bodycount::guest;
  using bodycount::fov::LoadMatrix;
  using bodycount::fov::Matrix;

  constexpr uint32_t kBodyPlayer = 1364; // handle
  constexpr uint32_t kWeaponNode = 32;
  constexpr uint32_t kWeaponHolder = 280;
  constexpr uint32_t kHolderCharacter = 32;
  // The same in the player and in a weapon's node.
  constexpr uint32_t kWorldMatrix = 16;
  constexpr uint32_t kCameraView = 352;
  constexpr uint32_t kCameraProjection = 480;

  struct Part
  {
    uint32_t weapon; // 0 = the hands
    uint32_t object;
    Matrix world;
  };

  struct Frame
  {
    std::vector<Part> parts;
    Matrix view;
    Matrix projection;
  };

  // The render thread is up to two frames behind the camera.
  using History = std::array<Frame, 4>;

  std::mutex g_mutex;
  std::vector<Part> g_updated; // since the last camera
  uint32_t g_player = 0;
  History g_history; // the newest first
  std::atomic<uint32_t> g_version{0};

  void AddUpdated(uint32_t weapon, uint32_t object)
  {
    if (std::ranges::find(g_updated, object, &Part::object) == g_updated.end())
    {
      g_updated.push_back({weapon, object, {}});
    }
  }

  // Asked for every object in the scene, so each thread keeps a copy instead of locking.
  const History &Recent()
  {
    thread_local History history;
    thread_local uint32_t version = 0;
    if (version != g_version.load(std::memory_order_acquire))
    {
      std::lock_guard lock(g_mutex);
      history = g_history;
      version = g_version.load(std::memory_order_relaxed);
    }
    return history;
  }

  bool Same(const Matrix &a, const Matrix &b)
  {
    return std::ranges::equal(a, b, [](float x, float y) { return std::abs(x - y) < 1e-5f; });
  }
} // namespace

namespace bodycount::fov::viewmodel
{
  bool OnCamera(const uint8_t *base, uint32_t camera)
  {
    std::lock_guard lock(g_mutex);
    Frame frame;
    frame.view = LoadMatrix(base + camera + kCameraView);
    frame.projection = LoadMatrix(base + camera + kCameraProjection);
    const bool paused = g_updated.empty();
    if (paused)
    {
      // Nothing moves, and the objects may be gone.
      frame.parts = g_history.front().parts;
    }
    else
    {
      frame.parts.swap(g_updated);
      for (Part &part : frame.parts)
      {
        part.world = LoadMatrix(base + part.object + kWorldMatrix);
      }
    }
    std::ranges::rotate(g_history, g_history.end() - 1);
    g_history.front() = std::move(frame);
    g_version.fetch_add(1, std::memory_order_release);
    return !paused;
  }

  bool IsPart(const uint8_t *world_matrix)
  {
    const Matrix world = LoadMatrix(world_matrix);
    return std::ranges::any_of(Recent(), [&](const Frame &frame) {
      return std::ranges::any_of(frame.parts,
                                 [&](const Part &part) { return Same(part.world, world); });
    });
  }

  bool IsSceneProjection(const uint8_t *projection)
  {
    // Most constants fail on the first number.
    const float width = guest::LoadF32(projection, 0);
    return std::ranges::any_of(Recent(), [&](const Frame &frame) {
      return frame.projection[0] != 0.0f && std::abs(frame.projection[0] - width) < 1e-5f &&
             Same(frame.projection, LoadMatrix(projection));
    });
  }

  bool IsPlayerWeapon(uint32_t weapon)
  {
    return weapon != 0 && std::ranges::contains(Recent().front().parts, weapon, &Part::weapon);
  }

  Matrix AsPart(const Matrix &world, float magnification)
  {
    const Matrix &view = Recent().front().view;
    Matrix in_view = Multiply(world, view);
    for (size_t row = 0; row < 4; ++row)
    {
      in_view[row * 4] *= magnification;
      in_view[row * 4 + 1] *= magnification;
    }
    return Multiply(in_view, Inverse(view));
  }
} // namespace bodycount::fov::viewmodel

// Places the first-person body, only the player's; r3 = the body.
REX_HOOK_RAW(sub_82B86858)
{
  if (const uint32_t handle = guest::LoadU32(base, ctx.r3.u32 + kBodyPlayer))
  {
    std::lock_guard lock(g_mutex);
    g_player = guest::LoadU32(base, handle);
    if (g_player != 0)
    {
      AddUpdated(0, g_player);
    }
  }
  __imp__sub_82B86858(ctx, base);
}

// Updates a weapon, anyone's; r3 = the weapon.
REX_HOOK_RAW(sub_82C55740)
{
  const uint32_t weapon = ctx.r3.u32;
  const uint32_t holder = guest::LoadU32(base, weapon + kWeaponHolder);
  const uint32_t node = guest::LoadU32(base, weapon + kWeaponNode);
  if (holder != 0 && node != 0)
  {
    std::lock_guard lock(g_mutex);
    if (g_player != 0 && guest::LoadU32(base, holder + kHolderCharacter) == g_player)
    {
      AddUpdated(weapon, node);
    }
  }
  __imp__sub_82C55740(ctx, base);
}
