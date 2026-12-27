#pragma once

namespace bodycount::aspect
{
  // 16:9 as a share of the frame's shape, 1 while the frame is 16:9.
  float DesignShare();

  struct Size
  {
    double width, height;
  };

  // The picture in a window of this size: it fills the window, or keeps its shape with bars
  // (present_letterbox).
  Size PictureIn(double width, double height);
} // namespace bodycount::aspect
