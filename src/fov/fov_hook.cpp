#include <atomic>
#include <cmath>
#include <numbers>

#include <rex/cvar.h>
#include <rex/hook.h>

#include "../guest_memory.h"
#include "../render/aspect_ratio.h"
#include "fov.h"

REXCVAR_DEFINE_DOUBLE(bodycount_fov_scale, 1.0, "Gameplay",
                      "Field of view: the player camera's view width and height times this "
                      "(1 = original). Weapon zoom keeps its ratio.")
    .range(bodycount::fov::kScaleMin, bodycount::fov::kScaleMax)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_82B86010);

namespace
{
  namespace guest = bodycount::guest;

  constexpr double kRadians = std::numbers::pi / 180.0;
  constexpr double kWide = 16.0 / 9.0;

  constexpr uint32_t kComponentFov = 16;
  constexpr uint32_t kComponentZoomFov = 196;
  // AimingSettingsDefaultWidescreenHorizontalFOV, degrees.
  constexpr uint32_t kHipHorizontalFov = 0x832CE860 + 236;

  std::atomic<float> g_game_fov{0.f};
  std::atomic<float> g_applied_fov{0.f};

  double HalfTan(double degrees)
  {
    return std::tan(degrees * 0.5 * kRadians);
  }

  double HorizontalDegrees(double vertical_half_tan)
  {
    return 2.0 * std::atan(vertical_half_tan * kWide / bodycount::aspect::DesignShare()) / kRadians;
  }

  bool Plausible(double degrees)
  {
    return degrees > 1.0 && degrees < 175.0;
  }
} // namespace

namespace bodycount::fov
{
  double ZoomRatio(const uint8_t *base, uint32_t look_component)
  {
    const double now = guest::LoadF32(base, look_component + kComponentZoomFov);
    const double hip = guest::LoadF32(base, kHipHorizontalFov);
    if (!Plausible(now) || !Plausible(hip))
    {
      return 1.0;
    }
    return HalfTan(now) * kWide / HalfTan(hip);
  }

  float LastGameFov() { return g_game_fov.load(std::memory_order_relaxed); }
  float LastAppliedFov() { return g_applied_fov.load(std::memory_order_relaxed); }
} // namespace bodycount::fov

// r3 = look component.
REX_HOOK_RAW(sub_82B86010)
{
  const uint32_t fov_address = ctx.r3.u32 + kComponentFov;
  __imp__sub_82B86010(ctx, base);

  const double game = guest::LoadF32(base, fov_address);
  if (!Plausible(game))
  {
    return;
  }
  const double scale = REXCVAR_GET(bodycount_fov_scale);
  const double half_tan = HalfTan(game);
  g_game_fov.store(float(HorizontalDegrees(half_tan)), std::memory_order_relaxed);
  g_applied_fov.store(float(HorizontalDegrees(half_tan * scale)), std::memory_order_relaxed);
  if (scale != 1.0)
  {
    guest::StoreF32(base, fov_address, float(2.0 * std::atan(half_tan * scale) / kRadians));
  }
}
