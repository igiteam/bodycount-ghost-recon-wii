#include "layout.h"

#include <algorithm>

#include "../../render/aspect_ratio.h"

namespace bodycount::settings::compare
{
  Layout::Layout(ImVec2 position, ImVec2 area) : origin(position), size(area)
  {
    scale = std::min(size.x / 960, size.y / 510);
    top = origin.y + 38 * scale;
    bottom = origin.y + size.y - 74 * scale;
    button_height = 40 * scale;
    const auto picture = aspect::PictureIn(size.x, size.y);
    picture_min = {origin.x + (size.x - float(picture.width)) / 2,
                   origin.y + (size.y - float(picture.height)) / 2};
    picture_max = {picture_min.x + float(picture.width), picture_min.y + float(picture.height)};
  }

  bool Layout::InPicture(ImVec2 point) const
  {
    return point.x >= picture_min.x && point.x <= picture_max.x && point.y > top && point.y < bottom;
  }

  bool Layout::InButton(const Span &span, ImVec2 point) const
  {
    return point.x >= X(span.from) && point.x < X(span.to) && point.y >= bottom &&
           point.y < bottom + button_height;
  }
} // namespace bodycount::settings::compare
