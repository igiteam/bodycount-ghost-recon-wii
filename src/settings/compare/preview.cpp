#include "preview.h"

#include <fstream>

#include <fmt/format.h>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/ui/shader_compile_activity.h>

namespace bodycount::settings::compare
{
  using namespace std::chrono_literals;

  namespace
  {
    // Frames begun before the change are still on their way to the screen.
    constexpr uint64_t kSettleFrames = 8;
    // The full jitter sequence at the supported ratios, as in the other titles.
    constexpr uint64_t kHistoryFrames = 72;

    enum class UpscalerState
    {
      kStarting,
      kRunning,
      kFailed,
    };
    struct UpscalerStatus
    {
      UpscalerState state = UpscalerState::kStarting;
      std::string message;
    };

    UpscalerStatus ReadUpscalerStatus(std::string_view provider)
    {
      std::ifstream file(rex::filesystem::GetExecutableFolder() / "logs" / "upscaler.log");
      std::string line;
      if (!std::getline(file, line) || file.eof())
        return {};
      const std::string_view name = provider == "dlss" ? "NVIDIA DLSS" :
                                    provider == "xess" ? "Intel XeSS" : "AMD FSR";
      if (!line.starts_with(name))
        return {};
      const auto status = std::string_view(line).substr(name.size());
      if (status.starts_with(" on, not used"))
        return {};
      const bool failed = status.starts_with(" unavailable") || status.starts_with(" failed");
      return {failed ? UpscalerState::kFailed : UpscalerState::kRunning,
              line.substr(0, line.rfind(", "))};
    }
    // Shader compilation is only reported once it has taken a while.
    constexpr auto kShadersKnown = rex::ui::ShaderCompileFilter::kShowAfter + 250ms;
    constexpr auto kCompileLimit = 60s;
    constexpr auto kFrameLimit = 10s;
  } // namespace

  void Preview::Start(const Option &option)
  {
    Stop();
    key_ = option.key;
    before_value_ = option.choices[option.before].value;
    after_value_ = option.choices[option.after].value;
    WaitFor(Phase::kBefore);
  }

  void Preview::ChangeAfter(const Option &option)
  {
    after_value_ = option.choices[option.after].value;
    after_.reset();
    if (before_)
      TakeAfter();
  }

  void Preview::Stop()
  {
    live_.Restore();
    before_.reset();
    after_.reset();
    phase_ = Phase::kStopped;
  }

  void Preview::WaitFor(Phase phase)
  {
    phase_ = phase;
    message_ = phase == Phase::kBefore ? "Rendering before..." : "Rendering after...";
    first_frame_ = last_frame_ = frames_.load();
    started_ = progressed_ = Clock::now();
  }

  void Preview::TakeAfter()
  {
    if (live_.Set(key_, after_value_))
      WaitFor(Phase::kAfter);
    else
      Fail("This value is unavailable");
  }

  bool Preview::Settled()
  {
    const auto now = Clock::now();
    const uint64_t frame = frames_.load();
    const auto provider = rex::cvar::GetFlagByName("native_temporal_upscaler");
    const bool history = !provider.empty() && provider != "off";
    const auto upscaler = history ? ReadUpscalerStatus(provider) : UpscalerStatus{};
    const bool starting = history && upscaler.state == UpscalerState::kStarting;
    if (history && upscaler.state == UpscalerState::kFailed)
    {
      Fail(upscaler.message);
      return false;
    }
    if (starting || rex::ui::IsShaderCompileIndicatorShown())
    {
      const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - started_);
      message_ = fmt::format("{}... {} s", starting ? "Starting the upscaler" : "Compiling shaders", elapsed.count());
      first_frame_ = last_frame_ = frame;
      progressed_ = now;
      if (elapsed > kCompileLimit)
        Fail(starting ? "The upscaler did not start" : "Shaders are still compiling. Try again later.");
      return false;
    }
    message_ = phase_ == Phase::kBefore ? "Rendering before..." : "Rendering after...";
    if (frame != last_frame_)
    {
      last_frame_ = frame;
      progressed_ = now;
    }
    else if (now - progressed_ > kFrameLimit)
    {
      Fail("The game draws no new frames");
      return false;
    }
    return frame - first_frame_ >= (history ? kHistoryFrames : kSettleFrames) &&
           (phase_ == Phase::kBefore || now - started_ >= kShadersKnown);
  }

  void Preview::Update()
  {
    if (phase_ != Phase::kBefore && phase_ != Phase::kAfter)
      return;
    const auto &expected = phase_ == Phase::kBefore ? before_value_ : after_value_;
    if (!rex::launcher::SameValue(rex::cvar::GetFlagByName(key_), expected))
    {
      Fail("The setting was changed elsewhere");
      return;
    }
    if (!Settled())
      return;
    Picture picture = CaptureFrame(drawer_);
    if (!picture)
    {
      Fail("The preview is unavailable");
      return;
    }
    if (phase_ == Phase::kBefore)
    {
      before_ = std::move(picture);
      TakeAfter();
      return;
    }
    after_ = std::move(picture);
    live_.Restore();
    phase_ = Phase::kReady;
  }

  void Preview::Fail(std::string reason)
  {
    live_.Restore();
    after_.reset();
    phase_ = Phase::kFailed;
    message_ = std::move(reason);
    REXLOG_WARN("Compare graphics: {} ({})", message_, key_);
  }
} // namespace bodycount::settings::compare
