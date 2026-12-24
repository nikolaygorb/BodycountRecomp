#pragma once

#include <algorithm>
#include <cstdint>

#include <rex/hook.h>

namespace bodycount::mouse
{
  struct Rect
  {
    float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;

    void Add(float x, float y)
    {
      left = std::min(left, x);
      right = std::max(right, x);
      top = std::min(top, y);
      bottom = std::max(bottom, y);
    }
    bool Contains(float x, float y) const
    {
      return x >= left && x <= right && y >= top && y <= bottom;
    }
    void Add(const Rect &rect)
    {
      Add(rect.left, rect.top);
      Add(rect.right, rect.bottom);
    }
    float Width() const { return right - left; }
    float Height() const { return bottom - top; }
    float Area() const { return Width() * Height(); }
  };

  Rect NodeRect(const PPCContext &ctx, uint8_t *base, uint32_t node);
  Rect ElementRect(const PPCContext &ctx, uint8_t *base, uint32_t element);
} // namespace bodycount::mouse
