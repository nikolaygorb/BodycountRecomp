#include <cstdint>

#include <rex/hook.h>

#include "../guest_memory.h"
#include "frame_rate.h"

REX_EXTERN(__imp__sub_8229B3B8);

namespace
{
  namespace guest = bodycount::guest;

  // The particle.
  constexpr uint32_t kPrevious = 0;  // xyz
  constexpr uint32_t kPosition = 16; // xyz
  constexpr uint32_t kRotation = 32; // xyz
  constexpr uint32_t kSpin = 44;     // the rotation's speed, slowed down by a drag
  constexpr uint32_t kSpinAxis = 48; // xyz
} // namespace

// r3 = particle, r5 = its parameters, v2 = dt in every lane.
REX_HOOK_RAW(sub_8229B3B8)
{
  const uint32_t particle = ctx.r3.u32;
  const float dt = ctx.v2.f32[0];
  if (ctx.r5.u32 == 0)
  {
    __imp__sub_8229B3B8(ctx, base);
    return;
  }

  const float share = dt * float(bodycount::timing::kConsoleFps);
  float position[3];
  float distance[3];
  for (uint32_t i = 0; i < 3; ++i)
  {
    position[i] = guest::LoadF32(base, particle + kPosition + i * 4);
    distance[i] = position[i] - guest::LoadF32(base, particle + kPrevious + i * 4);
  }
  const float spin = guest::LoadF32(base, particle + kSpin);

  __imp__sub_8229B3B8(ctx, base);

  const float full_spin = guest::LoadF32(base, particle + kSpin);
  const float new_spin = spin + (full_spin - spin) * share;
  guest::StoreF32(base, particle + kSpin, new_spin);

  for (uint32_t i = 0; i < 3; ++i)
  {
    const uint32_t position_at = particle + kPosition + i * 4;
    const float full_distance = guest::LoadF32(base, position_at) - position[i];
    const float new_distance = distance[i] + (full_distance - distance[i]) * share;
    const float new_position = position[i] + new_distance * share;
    guest::StoreF32(base, position_at, new_position);
    guest::StoreF32(base, particle + kPrevious + i * 4, new_position - new_distance);

    // The rotation already takes dt, but it was given the full frame's drag.
    const uint32_t rotation_at = particle + kRotation + i * 4;
    guest::StoreF32(base, rotation_at,
                    guest::LoadF32(base, rotation_at) +
                        guest::LoadF32(base, particle + kSpinAxis + i * 4) * dt *
                            (new_spin - full_spin));
  }
}
