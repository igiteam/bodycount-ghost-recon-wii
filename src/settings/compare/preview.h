#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>

#include "frame_capture.h"
#include "live_value.h"
#include "options.h"

namespace bodycount::settings::compare
{
  // Takes a picture of the game with each of an option's two values.
  class Preview
  {
  public:
    Preview(rex::ui::ImmediateDrawer &drawer, const std::atomic<uint64_t> &frames)
        : drawer_(drawer), frames_(frames)
    {
    }

    void Start(const Option &option);
    // Another value against the same first picture.
    void ChangeAfter(const Option &option);
    void Stop();
    void Update();

    bool Ready() const { return phase_ == Phase::kReady; }
    const Picture &Before() const { return before_; }
    const Picture &After() const { return after_; }
    // What is going on until both pictures are there.
    const std::string &Message() const { return message_; }

  private:
    using Clock = std::chrono::steady_clock;

    enum class Phase
    {
      kStopped,
      kBefore,
      kAfter,
      kReady,
      kFailed,
    };

    void WaitFor(Phase phase);
    void TakeAfter();
    bool Settled();
    void Fail(std::string reason);

    rex::ui::ImmediateDrawer &drawer_;
    const std::atomic<uint64_t> &frames_;
    Phase phase_ = Phase::kStopped;
    std::string key_, before_value_, after_value_;
    LiveValue live_;
    Picture before_, after_;
    std::string message_;
    uint64_t first_frame_ = 0; // of those drawn with the value
    uint64_t last_frame_ = 0;
    Clock::time_point started_{};
    Clock::time_point progressed_{};
  };
} // namespace bodycount::settings::compare
