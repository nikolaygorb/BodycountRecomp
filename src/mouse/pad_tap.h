#pragma once

#include <cstdint>

namespace bodycount::mouse
{
  // XINPUT_GAMEPAD.wButtons.
  enum class PadButton : uint16_t
  {
    kStart = 0x0010,
    kA = 0x1000,
    kB = 0x2000,
  };

  void TapPadButton(PadButton button);
} // namespace bodycount::mouse
