#include <cstdint>

#include <rex/hook.h>

#include "../settings/ego/hooks.h"
#include "exit_game.h"
#include "guest_screen.h"

REX_EXTERN(__imp__sub_82D6E488);

// Selects the current element of the screen r3.
REX_HOOK_RAW(sub_82D6E488)
{
  const uint32_t screen = ctx.r3.u32;
  const uint32_t element = bodycount::menu::CurrentElement(base, screen);
  __imp__sub_82D6E488(ctx, base);
  if (!element)
    return;
  bodycount::menu::SelectExit(ctx, base, element);
  bodycount::settings::ego::SelectSetting(ctx, base, screen);
}
