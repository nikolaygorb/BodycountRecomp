#include "pad_tap.h"

#include <chrono>
#include <mutex>

#include <rex/hook.h>

#include "../guest_memory.h"

REX_EXTERN(__imp__sub_827FC740);

namespace
{
  namespace guest = bodycount::guest;
  using Clock = std::chrono::steady_clock;

  constexpr uint32_t kFirstUser = 0;
  // XINPUT_STATE: the packet number changes with the pad, wButtons is the high half of the
  // word at +4.
  constexpr uint32_t kPacket = 0;
  constexpr uint32_t kButtons = 4;
  constexpr uint32_t kTapPacket = 0x80000000;

  // Three frames at the console's rate.
  constexpr auto kHoldTime = std::chrono::milliseconds(100);

  struct Tap
  {
    uint16_t buttons = 0;
    Clock::time_point until{};
  };
  std::mutex g_mutex;
  Tap g_tap;

  uint16_t HeldButtons()
  {
    std::lock_guard lock(g_mutex);
    return Clock::now() < g_tap.until ? g_tap.buttons : 0;
  }
} // namespace

void bodycount::mouse::TapPadButton(PadButton button)
{
  std::lock_guard lock(g_mutex);
  g_tap = {uint16_t(button), Clock::now() + kHoldTime};
}

// XInputGetState(r3 = user, r4 = XINPUT_STATE*).
REX_HOOK_RAW(sub_827FC740)
{
  const uint32_t user = ctx.r3.u32;
  const uint32_t state = ctx.r4.u32;
  __imp__sub_827FC740(ctx, base);
  if (user != kFirstUser || ctx.r3.u32 != 0)
  {
    return;
  }
  if (const uint32_t held = HeldButtons())
  {
    guest::StoreU32(base, state + kPacket, guest::LoadU32(base, state + kPacket) ^ kTapPacket);
    guest::StoreU32(base, state + kButtons, guest::LoadU32(base, state + kButtons) | held << 16);
  }
}
