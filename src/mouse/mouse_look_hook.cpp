#include <algorithm>
#include <cstdint>

#include <rex/cvar.h>
#include <rex/hook.h>

#include "../fov/fov.h"
#include "../guest_memory.h"
#include "mouse_look.h"

REXCVAR_DEFINE_BOOL(bodycount_mouse_zoom_scaling, true, "Mouse",
                    "Scale mouse look with the camera's field of view, so zoomed aiming turns "
                    "the picture by the same amount per mouse count")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_DOUBLE(bodycount_mouse_zoom_sensitivity, 1.0, "Mouse",
                      "Extra mouse look factor while zoomed in; the turn is already scaled to "
                      "the FOV")
    .range(0.01, 10.0)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_EXTERN(__imp__sub_82B6E078);

namespace
{
  namespace guest = bodycount::guest;

  // The turn vector: + = left / up.
  constexpr uint32_t kTurnYaw = 0;
  constexpr uint32_t kTurnPitch = 4;

  double ZoomFactor(const uint8_t *base, uint32_t look_component)
  {
    if (!REXCVAR_GET(bodycount_mouse_zoom_scaling))
    {
      return 1.0;
    }
    const double scale = bodycount::fov::ZoomRatio(base, look_component);
    if (scale >= 0.999)
    {
      return 1.0;
    }
    return std::clamp(scale * REXCVAR_GET(bodycount_mouse_zoom_sensitivity), 0.02, 1.0);
  }
} // namespace

// r3 = look component, r4 = player controller, r5 = the frame's turn.
REX_HOOK_RAW(sub_82B6E078)
{
  if (const auto turn = bodycount::mouse::MouseLook::Get().Consume())
  {
    const double factor = ZoomFactor(base, ctx.r3.u32);
    const uint32_t yaw = ctx.r5.u32 + kTurnYaw;
    const uint32_t pitch = ctx.r5.u32 + kTurnPitch;
    guest::StoreF32(base, yaw, guest::LoadF32(base, yaw) - float(turn->yaw * factor));
    guest::StoreF32(base, pitch, guest::LoadF32(base, pitch) + float(turn->pitch * factor));
  }
  __imp__sub_82B6E078(ctx, base);
}
