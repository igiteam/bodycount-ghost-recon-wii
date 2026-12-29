#pragma once

#include <cstdint>
#include <filesystem>

namespace rex
{
  class Runtime;
}

namespace bodycount::engine::scene
{
  void Initialize(rex::Runtime &runtime, const std::filesystem::path &directory);
  void Shutdown();
  bool Enabled();
  bool Active();
  void OnCamera(uint32_t camera, uint32_t caller);
  void OnShader(bool pixel, uint32_t object, uint32_t microcode);
  void AfterDraw(uint32_t device);
  void BeforeResolve(uint32_t device, uint32_t flags);
  void AfterResolve(uint32_t device);
  void BeforeSwap(uint32_t device);
  void AfterSwap(uint32_t device);
} // namespace bodycount::engine::scene
