#include "frame_capture.h"

#include <cstring>

#include <rex/runtime.h>
#include <rex/system/interfaces/graphics.h>
#include <rex/ui/presenter.h>

namespace bodycount::settings::compare
{
  namespace
  {
    constexpr size_t kPixelSize = 4;

    // A texture takes rows without padding, and the frame's fourth channel is undefined.
    void PackOpaque(rex::ui::RawImage &frame)
    {
      const size_t row = frame.width * kPixelSize;
      for (size_t y = 0; y < frame.height; ++y)
      {
        uint8_t *packed = frame.data.data() + y * row;
        std::memmove(packed, frame.data.data() + y * frame.stride, row);
        for (size_t alpha = kPixelSize - 1; alpha < row; alpha += kPixelSize)
          packed[alpha] = 0xFF;
      }
    }
  } // namespace

  Picture CaptureFrame(rex::ui::ImmediateDrawer &drawer)
  {
    auto *runtime = rex::Runtime::instance();
    auto *graphics = runtime ? runtime->graphics_system() : nullptr;
    auto *presenter = graphics ? graphics->presenter() : nullptr;
    rex::ui::RawImage frame;
    if (!presenter || !presenter->CaptureGuestOutput(frame) || !frame.width || !frame.height)
      return nullptr;
    PackOpaque(frame);
    return drawer.CreateTexture(frame.width, frame.height, rex::ui::ImmediateTextureFilter::kLinear,
                                false, frame.data.data());
  }
} // namespace bodycount::settings::compare
