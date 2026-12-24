#include <cstdint>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

#include "../guest_memory.h"

REXCVAR_DEFINE_BOOL(bodycount_skip_intro, true, "Gameplay",
                    "Skip the logo video at start (restart required)");

REX_EXTERN(__imp__sub_82B04270);

namespace
{
  using bodycount::guest::LoadU32;

  constexpr uint32_t kStateLoading = 120;
  constexpr uint32_t kStateVideoEnded = 121;

  constexpr uint32_t kGuiManager = 0x8327AB9C;
  constexpr uint32_t kGuiVideoPlayer = 688;
  constexpr uint32_t kPlayerStop = 10;
  constexpr uint32_t kPlayerMovie = 280;
  constexpr uint32_t kMovieStatus = 8;
  constexpr uint32_t kMoviePlaying = 1;
} // namespace

REX_HOOK_RAW(sub_82B04270)
{
  const uint32_t state = ctx.r3.u32;
  __imp__sub_82B04270(ctx, base);
  if (!REXCVAR_GET(bodycount_skip_intro) || base[state + kStateLoading] ||
      base[state + kStateVideoEnded])
  {
    return;
  }
  const uint32_t gui = LoadU32(base, kGuiManager);
  const uint32_t player = gui ? LoadU32(base, gui + kGuiVideoPlayer) : 0;
  const uint32_t movie = player ? LoadU32(base, player + kPlayerMovie) : 0;
  if (movie && LoadU32(base, movie + kMovieStatus) == kMoviePlaying && !base[player + kPlayerStop])
  {
    base[player + kPlayerStop] = 1;
    REXLOG_INFO("bodycount_skip_intro: logo video skipped");
  }
}
