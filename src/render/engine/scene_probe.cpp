#include "scene_probe.h"
#include "device_layout.h"
#include "scene_camera.h"

#include <atomic>
#include <chrono>
#include <fstream>
#include <mutex>
#include <optional>
#include <unordered_map>

#include <rex/cvar.h>
#include <rex/graphics/title_shader.h>
#include <rex/hash.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/interfaces/graphics.h>

#include "../../timing/frame_rate.h"

REXCVAR_DEFINE_BOOL(bodycount_engine_scene_stream, false, "Render/Engine",
                    "Force scene annotations for native scene diagnostics.")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(bodycount_engine_capture_request, 0, "Render/Engine",
                     "Change to a new nonzero value to export the next scene frame.")
    .range(0, INT32_MAX)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(bodycount_engine_capture_frames, 1, "Render/Engine",
                     "Consecutive frames to export per capture request.")
    .range(1, 4)
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_INT32(bodycount_engine_capture_delay_frames, 0, "Render/Engine",
                     "Delay scene capture to allow the debug overlay to close.")
    .range(0, 600)
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(bodycount_engine_scene_probe, false, "Render/Engine",
                    "Export full-size color resolve probes for a requested diagnostic frame.")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace bodycount::engine::scene
{
  namespace
  {
    using namespace rex::graphics::title;
    using Clock = std::chrono::steady_clock;
    // Verified from the actual shader code and ordered target exports. The first
    // is the final 3D composition (including sky, weapon, smoke) before the bloom
    // and tone mapping chain. The second stretches that chain to the front buffer,
    // before the menu/HUD. The shader identities survive object reallocation.
    constexpr uint64_t kSceneEndPixel = 0xCF9E8AEA8F7232BDull;
    constexpr uint64_t kPostEndPixel = 0xE5028E9C35E07E46ull;

    rex::memory::Memory *memory = nullptr;
    rex::system::IGraphicsSystem *graphics = nullptr;
    std::filesystem::path report_dir;
    std::atomic<bool> enabled{false}, active{false};
    std::mutex render_mutex, camera_mutex, shader_mutex;
    std::array<camera::Sample, 4> cameras{};
    size_t camera_count = 0, camera_next = 0;
    std::unordered_map<uint32_t, uint64_t> pixel_shaders;

    uint64_t frame = 1, session = 0;
    uint32_t presentation_device = 0;
    uint64_t views = 0, ends = 0, posts = 0, frame_ends = 0, ring_skips = 0;
    uint64_t camera_matches = 0, unclosed_views = 0;
    unsigned view_attempts = 0;
    bool view_marked = false, scene_ended = false, post_ended = false, frame_ended = false;
    std::optional<ScenePoint> deferred_resolve;
    DeviceState view_state{}, deferred_state{};
    camera::Sample current_camera{}, previous_camera{};
    bool have_previous_camera = false, capture = false;
    int last_capture_request = 0;
    int capture_remaining = 0, capture_delay = 0;
    float delta_seconds = 0;
    Clock::time_point last_swap{};

    bool StreamWanted()
    {
      const auto frames = rex::cvar::GetFlagByName("native_scene_frames");
      const auto sr = rex::cvar::GetFlagByName("native_temporal_upscaler");
      const auto fg = rex::cvar::GetFlagByName("native_frame_generation");
      return REXCVAR_GET(bodycount_engine_scene_stream) || frames == "true" || frames == "1" ||
             (!sr.empty() && sr != "off") || (!fg.empty() && fg != "off");
    }

    uint8_t *Access(uint32_t address, uint32_t bytes, bool write = false)
    {
      if (!address || uint64_t(address) + bytes > 0x100000000ull)
        return nullptr;
      const auto access = memory->QueryRangeAccess(address, bytes);
      if (access == rex::memory::PageAccess::kNoAccess || (write && !(uint32_t(access) & 2)))
        return nullptr;
      return memory->TranslateVirtual<uint8_t *>(address);
    }

    uint64_t PixelHash(uint32_t object)
    {
      std::lock_guard lock(shader_mutex);
      const auto found = pixel_shaders.find(object);
      return found == pixel_shaders.end() ? 0 : found->second;
    }

    bool Queue(uint32_t device, ScenePoint point, uint32_t width, uint32_t height,
               const camera::Sample *sample = nullptr, uint64_t source = 0)
    {
      auto *d = Access(device, kDeviceBytes, true);
      if (!d || !Snapshot(d).annotatable)
        return false;
      const uint32_t cursor = guest::LoadU32(d, kRingCursor);
      const uint32_t safe_end = guest::LoadU32(d, kRingSafeEnd);
      constexpr uint32_t bytes = (uint32_t(kSceneWords) + 1) * 4;
      // Cursor is the last written word. Use only reserved, writable ring space.
      if (!cursor || (cursor & 3) || uint64_t(cursor) + bytes > safe_end ||
          uint64_t(cursor) + bytes + 4 > 0x100000000ull)
      {
        ++ring_skips;
        return false;
      }
      auto *out = Access(cursor + 4, bytes, true);
      if (!out)
        return false;
      SceneMarker marker;
      marker.point = point;
      marker.frame = frame;
      marker.session = session;
      marker.device = device;
      marker.width = width;
      marker.height = height;
      marker.source_hash = source;
      if (capture)
        marker.flags |= kSceneCapture;
      if (sample)
      {
        marker.flags |= kSceneCamera;
        marker.camera = sample->matrices;
        marker.delta_time = delta_seconds;
        marker.meters_per_unit = 1;
        // The entire anamorphic 1024x720 view is stretched to 1280x720.
        marker.frame_width = kFrameWidth;
        marker.frame_height = kFrameHeight;
        if (!delta_seconds)
          marker.flags |= kSceneNoFrameGeneration;
        if (!have_previous_camera || std::hypot(sample->eye[0] - previous_camera.eye[0],
                                                sample->eye[1] - previous_camera.eye[1],
                                                sample->eye[2] - previous_camera.eye[2]) > 5.0)
        {
          marker.flags |= kSceneReset;
          marker.reset_reason = 1;
        }
      }
      const auto words = EncodeScene(marker);
      guest::StoreU32(out, 0, SceneHeader());
      for (size_t i = 0; i < words.size(); ++i)
        guest::StoreU32(out, uint32_t(i + 1) * 4, words[i]);
      guest::StoreU32(d, kRingCursor, cursor + bytes);
      return true;
    }

    void Report()
    {
      if (report_dir.empty())
        return;
      std::array<uint64_t, 5> stats{};
      graphics->QueryTitleSceneStats(stats.data(), uint32_t(stats.size()));
      std::ofstream out(report_dir / "scene-producer.json");
      out << "{\"frames\":" << frame - 1 << ",\"views\":" << views << ",\"scene_ends\":" << ends
          << ",\"post_ends\":" << posts << ",\"frame_ends\":" << frame_ends
          << ",\"camera_matches\":" << camera_matches << ",\"unclosed_views\":" << unclosed_views
          << ",\"ring_skips\":" << ring_skips << ",\"sdk_consumed\":" << stats[0]
          << ",\"sdk_completed\":" << stats[1] << ",\"sdk_failed\":" << stats[2]
          << ",\"sdk_views\":" << stats[3] << "}\n";
    }

    bool MarkEnd(uint32_t device, ScenePoint point, const DeviceState &state)
    {
      if (!Queue(device, point, uint32_t(state.viewport[2]), uint32_t(state.viewport[3])))
        return false;
      if (point == ScenePoint::kSceneEnd)
      {
        scene_ended = true;
        ++ends;
      }
      else
      {
        post_ended = true;
        ++posts;
      }
      return true;
    }
  } // namespace

  void Initialize(rex::Runtime &runtime, const std::filesystem::path &directory)
  {
    graphics = runtime.graphics_system();
    if (!graphics || graphics->GetTitleSceneProtocolVersion() < kSceneProtocolVersion)
      return;
    memory = runtime.memory();
    report_dir = directory;
    session = uint64_t(Clock::now().time_since_epoch().count());
    if (!report_dir.empty())
    {
      rex::cvar::SetFlagByName("native_scene_probe_dir", (report_dir / "native").string());
      rex::cvar::SetFlagByName("native_scene_probe_tracking", "true");
    }
    active.store(StreamWanted());
    enabled.store(true);
    REXLOG_INFO("Bodycount engine: scene protocol {} available", kSceneProtocolVersion);
  }

  void Shutdown()
  {
    if (!enabled.exchange(false))
      return;
    active.store(false);
    std::lock_guard lock(render_mutex);
    Report();
  }

  bool Enabled()
  {
    return enabled.load(std::memory_order_relaxed);
  }
  bool Active()
  {
    return active.load(std::memory_order_relaxed);
  }

  void OnCamera(uint32_t address, uint32_t caller)
  {
    if (!Active() || (caller != 0x82C6B408 && caller != 0x82D8C380))
      return;
    const auto *bytes = Access(address, camera::kCameraBytes);
    camera::Sample sample;
    if (!bytes || !camera::Read(bytes, sample))
      return;
    std::lock_guard lock(camera_mutex);
    cameras[camera_next] = sample;
    camera_next = (camera_next + 1) % cameras.size();
    camera_count = std::min(camera_count + 1, cameras.size());
  }

  void OnShader(bool pixel, uint32_t object, uint32_t microcode)
  {
    if (!pixel || !Enabled() || object > UINT32_MAX - kPixelShaderHeaderOffset)
      return;
    const uint32_t header_address = object + kPixelShaderHeaderOffset;
    const auto *header = Access(header_address, 36);
    if (!header)
      return;
    const uint32_t size = guest::LoadU32(header, 4), code_size = guest::LoadU32(header, 8);
    if (size < 36 || size > 65536 || size % 4 || !code_size || code_size > 1048576)
      return;
    header = Access(header_address, size);
    const auto *code = Access(microcode, code_size);
    if (!header || !code)
      return;
    const auto shaders =
        FindContainedShaders({reinterpret_cast<const uint32_t *>(header), size / 4});
    std::lock_guard lock(shader_mutex);
    pixel_shaders[object] =
        shaders[0] ? XXH3_64bits(code + shaders[0]->offset, shaders[0]->size) : 0;
  }

  void AfterDraw(uint32_t device)
  {
    std::lock_guard lock(render_mutex);
    if (!Active() || device != presentation_device || scene_ended ||
        (view_marked && view_attempts >= 32))
      return;
    const auto *bytes = Access(device, kDeviceBytes);
    if (!bytes)
      return;
    const auto state = Snapshot(bytes);
    if (!state.MainView() || !state.vs || !state.ps || !(state.depth_control & 2))
      return;
    // Match to the camera actually uploaded by this draw, including frames in
    // which the culling thread has already started preparing the next frame.
    std::optional<camera::Sample> sample;
    {
      std::lock_guard lock(camera_mutex);
      for (size_t i = 0; i < camera_count; ++i)
      {
        const auto &candidate = cameras[(camera_next + cameras.size() - i - 1) % cameras.size()];
        if (camera::MatchesDraw(bytes + kConstants, candidate))
        {
          sample = candidate;
          break;
        }
      }
    }
    if (!sample)
      return;
    ++camera_matches;
    ++view_attempts;
    if (view_marked && view_attempts != 8 && view_attempts != 32)
      return;
    if (Queue(device, ScenePoint::kView, kSceneWidth, kSceneHeight, &*sample))
    {
      view_marked = true;
      view_state = state;
      current_camera = *sample;
      ++views;
    }
  }

  void BeforeResolve(uint32_t device, uint32_t flags)
  {
    std::lock_guard lock(render_mutex);
    if (!Active() || device != presentation_device)
      return;
    deferred_resolve.reset();
    if ((flags & 7) != 0)
      return;
    const auto *bytes = Access(device, kDeviceBytes);
    if (!bytes)
      return;
    const auto state = Snapshot(bytes);
    if (!state.MainView() && !state.FullFrame())
      return;
    const uint64_t shader = PixelHash(state.ps);
    if (capture && REXCVAR_GET(bodycount_engine_scene_probe))
      Queue(device, ScenePoint::kProbe, uint32_t(state.viewport[2]), uint32_t(state.viewport[3]),
            nullptr, shader);
    if (!view_marked)
      return;
    std::optional<ScenePoint> point;
    if (!scene_ended && state.MainView() && state.SameTargets(view_state) &&
        shader == kSceneEndPixel)
      point = ScenePoint::kSceneEnd;
    if (scene_ended && !post_ended && state.FullFrame() && shader == kPostEndPixel)
      point = ScenePoint::kPostEnd;
    if (point && !MarkEnd(device, *point, state))
    {
      deferred_resolve = point;
      deferred_state = state;
    }
  }

  void AfterResolve(uint32_t device)
  {
    std::lock_guard lock(render_mutex);
    if (!Active() || device != presentation_device || !deferred_resolve)
      return;
    const auto *bytes = Access(device, kDeviceBytes);
    if (bytes && Snapshot(bytes).SameTargets(deferred_state))
      MarkEnd(device, *deferred_resolve, deferred_state);
    deferred_resolve.reset();
  }

  void BeforeSwap(uint32_t device)
  {
    std::lock_guard lock(render_mutex);
    if (Active() && Queue(device, ScenePoint::kFrameEnd, kFrameWidth, kFrameHeight))
    {
      frame_ended = true;
      ++frame_ends;
    }
  }

  void AfterSwap(uint32_t device)
  {
    std::lock_guard lock(render_mutex);
    if (!Enabled())
      return;
    presentation_device = device;
    if (Active() && !frame_ended && Queue(device, ScenePoint::kFrameEnd, kFrameWidth, kFrameHeight))
      ++frame_ends;
    if (view_marked && !scene_ended)
      ++unclosed_views;
    have_previous_camera = scene_ended;
    if (scene_ended)
      previous_camera = current_camera;
    view_marked = scene_ended = post_ended = frame_ended = false;
    view_attempts = 0;
    deferred_resolve.reset();
    const auto now = Clock::now();
    const float dt = timing::GameDt();
    delta_seconds = std::isfinite(dt) && dt > 0 && dt < 0.25f ? dt : 0;
    if (!delta_seconds && last_swap != Clock::time_point{})
      delta_seconds = std::clamp(std::chrono::duration<float>(now - last_swap).count(), 0.f, 0.25f);
    last_swap = now;
    ++frame;
    if ((frame - 1) % 120 == 0)
      Report();
    const int request = REXCVAR_GET(bodycount_engine_capture_request);
    if (request && request != last_capture_request && !report_dir.empty())
    {
      capture_remaining = REXCVAR_GET(bodycount_engine_capture_frames);
      capture_delay = REXCVAR_GET(bodycount_engine_capture_delay_frames);
    }
    last_capture_request = request;
    capture = capture_remaining > 0 && capture_delay == 0;
    if (capture_delay > 0)
      --capture_delay;
    else if (capture)
      --capture_remaining;
    const bool wanted = StreamWanted() || capture;
    if (!wanted && active.exchange(false, std::memory_order_relaxed))
    {
      std::lock_guard camera_lock(camera_mutex);
      camera_count = camera_next = 0;
    }
    active.store(wanted, std::memory_order_relaxed);
  }
} // namespace bodycount::engine::scene
