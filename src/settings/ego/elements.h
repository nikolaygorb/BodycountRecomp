#pragma once

#include <cstdint>

#include "../../menu/guest_screen.h"
#include "screen.h"

namespace bodycount::settings::ego
{
  // The entry of an element in the screen's map. Both screens have all of them.
  uint32_t FindEntry(const ScreenCall &call, const menu::GuestId &id);
  uint32_t FindElement(const ScreenCall &call, const menu::GuestId &id);
} // namespace bodycount::settings::ego
