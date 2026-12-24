#include <cstdint>

#include <rex/hook.h>

#include "../guest_memory.h"
#include "frame_rate.h"

REX_EXTERN(__imp__sub_82B49500);

namespace
{
  namespace guest = bodycount::guest;

  // The weapon.
  constexpr uint32_t kDipOffset = 1352;

  // dt * 30 is not always exactly 1 at 30 FPS.
  constexpr float kStepTolerance = 1e-3f;

  struct Dip
  {
    uint32_t weapon = 0;
    float shown = 0.0f; // the offset the game was left with
    float previous = 0.0f;
    float current = 0.0f;
    float time = 0.0f; // since the current step, in steps: (-1, 0]
  };

  Dip g_dip;
} // namespace

// r3 = weapon. Called once a frame while the dip lasts.
REX_HOOK_RAW(sub_82B49500)
{
  const uint32_t weapon = ctx.r3.u32;
  const uint32_t offset_at = weapon + kDipOffset;
  const float offset = guest::LoadF32(base, offset_at);
  if (g_dip.weapon != weapon || g_dip.shown != offset)
  {
    // Another landing has set the offset.
    g_dip = {weapon, offset, offset, offset, 0.0f};
  }

  g_dip.time += bodycount::timing::ConsoleSteps();
  while (g_dip.time > kStepTolerance)
  {
    guest::StoreF32(base, offset_at, g_dip.current);
    PPCContext call = ctx;
    __imp__sub_82B49500(call, base);
    g_dip.previous = g_dip.current;
    g_dip.current = guest::LoadF32(base, offset_at);
    g_dip.time -= 1.0f;
  }

  g_dip.shown = g_dip.previous + (g_dip.current - g_dip.previous) * (g_dip.time + 1.0f);
  guest::StoreF32(base, offset_at, g_dip.shown);
}
