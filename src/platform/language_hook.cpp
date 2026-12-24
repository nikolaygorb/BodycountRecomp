#include <cstdint>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/system/flags.h>

#include "language.h"

REX_EXTERN(__imp__sub_827FC4A0);

namespace
{
  enum XLanguage : uint32_t
  {
    kEnglish = 1,
    kGerman = 3,
    kFrench = 4,
    kSpanish = 5,
    kItalian = 6,
  };
} // namespace

bool bodycount::platform::IsShippedLanguage(uint32_t language)
{
  switch (language)
  {
  case kEnglish:
  case kGerman:
  case kFrench:
  case kSpanish:
  case kItalian:
    return true;
  default:
    return false;
  }
}

REX_HOOK_RAW(sub_827FC4A0)
{
  __imp__sub_827FC4A0(ctx, base);
  if (bodycount::platform::IsShippedLanguage(ctx.r3.u32))
  {
    return;
  }

  static bool warned = false;
  if (!warned)
  {
    warned = true;
    REXLOG_WARN("user_language = {} is not on the Bodycount disc (1, 3, 4, 5, 6); using English",
                REXCVAR_GET(user_language));
  }
  ctx.r3.u64 = kEnglish;
}
