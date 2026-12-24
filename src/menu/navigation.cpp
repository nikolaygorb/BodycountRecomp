#include "navigation.h"

#include "guest_screen.h"

REX_EXTERN(__imp__sub_82D4BCE0);
REX_EXTERN(__imp__sub_82D6EA28);

namespace
{
  using bodycount::guest::LoadU32;
  using bodycount::guest::StoreU32;

  // The menus run on one guest thread.
  uint32_t g_target = 0; // the element sub_82D4BCE0 answers with
} // namespace

void bodycount::menu::MoveTo(const PPCContext &ctx, uint8_t *base, uint32_t screen, uint32_t entry)
{
  const uint32_t element = LoadU32(base, entry + kEntryElement);
  // Without a current element the first move only takes the first one.
  for (int move = 0; move < 2 && CurrentElement(base, screen) != element; ++move)
  {
    g_target = element;
    PPCContext call = ctx;
    call.r3.u64 = screen;
    call.r4.u64 = 1; // down
    __imp__sub_82D6EA28(call, base);
    g_target = 0;
  }
}

// The neighbour of the screen's (r3) current element: its id goes to r5.
REX_HOOK_RAW(sub_82D4BCE0)
{
  if (g_target)
  {
    for (uint32_t offset = 0; offset < sizeof(bodycount::menu::GuestId); offset += 4)
      StoreU32(base, ctx.r5.u32 + offset,
               LoadU32(base, g_target + bodycount::menu::kElementId + offset));
    ctx.r3.u64 = 1;
    return;
  }
  __imp__sub_82D4BCE0(ctx, base);
}
