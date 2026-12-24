#include "frame_rate.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <string>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>
#include <rex/thread.h>

#include "../guest_memory.h"

REXCVAR_DEFINE_INT32(bodycount_target_fps, 60, "Gameplay",
                     "Game frame rate limit in FPS (30 = console)")
    .range(bodycount::timing::kConsoleFps, bodycount::timing::kMaxFps)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_82771000);
REX_EXTERN(__imp__sub_822E2048);

namespace
{
  using bodycount::timing::kConsoleFps;
  namespace guest = bodycount::guest;

  // The engine's frame timer.
  constexpr uint32_t kTimerMode = 8;     // u32
  constexpr uint32_t kTimerCap = 24;     // double, the longest step
  constexpr uint32_t kTimerCapped = 57;  // u8

  // The game's dt, set once a frame by sub_82C28D48.
  constexpr uint32_t kGameDt = 0x83145F38;

  // The D3D device's presentation interval: how many vblanks a frame stays on the screen.
  constexpr uint32_t kDeviceInterval = 13872;

  enum TimerMode : uint32_t
  {
    kMeasured = 1,
    kFixedStep = 3,
  };

  std::atomic<int32_t> g_target_fps{kConsoleFps};

  void UpdateFrameRate()
  {
    // The range isn't checked for a value from the command line or the environment.
    const auto fps = std::clamp(REXCVAR_GET(bodycount_target_fps), kConsoleFps,
                                bodycount::timing::kMaxFps);
    // 30 FPS flips every other 60 Hz vblank, as on the console. Other rates flip every vblank.
    rex::cvar::SetFlagByName("guest_vblank_rate",
                             std::to_string(fps == kConsoleFps ? 2 * fps : fps));
    g_target_fps.store(fps, std::memory_order_relaxed);
  }

  // Without vsync no vblank paces the game.
  void PaceFrame(int32_t fps)
  {
    using Clock = std::chrono::steady_clock;
    static thread_local Clock::time_point previous{};

    if (rex::cvar::Query<bool>("vsync"))
    {
      previous = {};
      return;
    }
    const auto deadline = previous + std::chrono::nanoseconds{1'000'000'000 / fps};
    const auto now = Clock::now();
    if (deadline > now)
    {
      rex::thread::Sleep(std::chrono::ceil<std::chrono::microseconds>(deadline - now));
    }
    previous = std::max(deadline, now);
  }
} // namespace

namespace bodycount::timing
{
  void InitializeFrameRate()
  {
    rex::cvar::RegisterChangeCallback("bodycount_target_fps",
                                      [](auto, auto) { UpdateFrameRate(); });
    UpdateFrameRate();
  }

  float GameDt()
  {
    return guest::LoadF32(rex::system::kernel_memory()->virtual_membase(), kGameDt);
  }

  float ConsoleSteps()
  {
    return GameDt() * float(kConsoleFps);
  }
} // namespace bodycount::timing

// The timer's update, once a frame from the main loop (r3 = timer).
REX_HOOK_RAW(sub_82771000)
{
  const uint32_t timer = ctx.r3.u32;
  const uint32_t mode = guest::LoadU32(base, timer + kTimerMode);
  const int32_t fps = g_target_fps.load(std::memory_order_relaxed);
  PaceFrame(fps);
  if (fps > kConsoleFps && mode == kFixedStep)
  {
    // The step never gets longer than the console's: a slow frame slows the game down, as it
    // always did, instead of giving the physics a step they never had to take.
    const double cap = guest::LoadF64(base, timer + kTimerCap);
    const uint8_t capped = base[timer + kTimerCapped];
    guest::StoreU32(base, timer + kTimerMode, kMeasured);
    guest::StoreF64(base, timer + kTimerCap, 1.0 / kConsoleFps);
    base[timer + kTimerCapped] = 1;
    __imp__sub_82771000(ctx, base);
    guest::StoreU32(base, timer + kTimerMode, mode);
    guest::StoreF64(base, timer + kTimerCap, cap);
    base[timer + kTimerCapped] = capped;
    return;
  }
  __imp__sub_82771000(ctx, base);
}

// D3D's SynchronizeToPresentationInterval, before the renderer's swap (r3 = device). The game
// asks for two vblanks.
REX_HOOK_RAW(sub_822E2048)
{
  const uint32_t interval = ctx.r3.u32 + kDeviceInterval;
  const uint32_t original = guest::LoadU32(base, interval);
  if (g_target_fps.load(std::memory_order_relaxed) > kConsoleFps)
  {
    guest::StoreU32(base, interval, 1);
  }
  __imp__sub_822E2048(ctx, base);
  guest::StoreU32(base, interval, original);
}
