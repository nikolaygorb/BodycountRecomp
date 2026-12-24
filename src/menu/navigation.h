#pragma once

#include <cstdint>

#include <rex/hook.h>

namespace bodycount::menu
{
  // entry: the element's entry in the screen's map. Highlight, sounds and the screen's components
  // follow as with the pad.
  void MoveTo(const PPCContext &ctx, uint8_t *base, uint32_t screen, uint32_t entry);
} // namespace bodycount::menu
