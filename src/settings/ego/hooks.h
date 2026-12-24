#pragma once

#include <cstdint>

#include <rex/hook.h>

namespace bodycount::settings::ego
{
  // The current element of the menu screen was selected.
  void SelectSetting(const PPCContext &ctx, uint8_t *base, uint32_t screen);
} // namespace bodycount::settings::ego
