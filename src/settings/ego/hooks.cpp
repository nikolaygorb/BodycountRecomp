#include "hooks.h"

#include "../../guest_memory.h"
#include "layout.h"
#include "screen.h"

REX_EXTERN(__imp__sub_82D6A9C0);
REX_EXTERN(__imp__sub_82D6E6B8);
REX_EXTERN(__imp__sub_82D6EA28);
REX_EXTERN(sub_82D1BFB8);

namespace
{
  using bodycount::guest::LoadU32;
  using namespace bodycount::settings;

  constexpr uint32_t kMenuManager = 0x8327ABB0;
  constexpr uint32_t kManagerBusy = 20; // a byte: ignores the pad
  constexpr uint32_t kInput = 0x8327AC0C;
  constexpr uint32_t kActionBack = 0x83283454;

  // The events of sub_82D6A9C0.
  constexpr uint32_t kActivate = 0;
  constexpr uint32_t kUpdate = 4;

  // The menus run on one guest thread, and only one of the two screens is open.
  ego::Screen g_screen;

  bool IsOurs(const uint8_t *base, uint32_t screen)
  {
    const uint32_t id = screen + bodycount::menu::kScreenId;
    return bodycount::menu::HasId(base, id, ego::kFrontEndScreen) ||
           bodycount::menu::HasId(base, id, ego::kPauseScreen);
  }

  bool BackPressed(const PPCContext &ctx, uint8_t *base)
  {
    if (base[LoadU32(base, kMenuManager) + kManagerBusy])
      return false;
    PPCContext call = ctx;
    call.r1.u64 = (ctx.r1.u32 - 0x100) & ~0xFu;
    call.r3.u64 = LoadU32(base, kInput);
    call.r4.u64 = LoadU32(base, kActionBack);
    call.r5.s64 = -1; // of any player
    sub_82D1BFB8(call, base);
    return call.r3.u8 != 0;
  }
} // namespace

void bodycount::settings::ego::SelectSetting(const PPCContext &ctx, uint8_t *base, uint32_t screen)
{
  if (IsOurs(base, screen))
    g_screen.Select({ctx, base, screen});
}

// Moves the highlight of the screen r3: r4 = up, down, left, right.
REX_HOOK_RAW(sub_82D6EA28)
{
  if (!IsOurs(base, ctx.r3.u32))
  {
    __imp__sub_82D6EA28(ctx, base);
    return;
  }
  const ego::ScreenCall call{ctx, base, ctx.r3.u32};
  const int step = ctx.r4.u32 % 2 ? 1 : -1;
  if (ctx.r4.u32 < 2)
    g_screen.Move(call, step);
  else
    g_screen.Change(call, step);
}

REX_HOOK_RAW(sub_82D6E6B8)
{
  if (IsOurs(base, ctx.r3.u32) && BackPressed(ctx, base) &&
      g_screen.Back({ctx, base, ctx.r3.u32}))
    return;
  __imp__sub_82D6E6B8(ctx, base);
}

// Tells the screen r3 and its elements about the event r4.
REX_HOOK_RAW(sub_82D6A9C0)
{
  const uint32_t screen = ctx.r3.u32;
  if (IsOurs(base, screen))
  {
    if (ctx.r4.u32 == kActivate)
      g_screen.Open();
    else if (ctx.r4.u32 == kUpdate)
      g_screen.Draw({ctx, base, screen});
  }
  __imp__sub_82D6A9C0(ctx, base);
}
