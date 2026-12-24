#include <cmath>
#include <numbers>

#include <rex/ppc/context.h>

#include "frame_rate.h"

// The substeps are counted in 1/30 s and rounded down: a shorter frame would get none.
void BodycountAnimationSubsteps(PPCRegister &substeps, PPCRegister &dt)
{
  if (substeps.s32 == 0 && dt.f64 > 0.0)
  {
    substeps.u64 = 1;
  }
}

// step holds the constant 1/30.
void BodycountFrameStep(PPCRegister &step)
{
  if (const float dt = bodycount::timing::GameDt(); dt > 0.0f)
  {
    step.f64 = dt;
  }
}

// amount is meant for a frame of 1/30 s.
void BodycountPerFrameAmount(PPCRegister &amount)
{
  amount.f64 = float(amount.f64 * bodycount::timing::ConsoleSteps());
}

// share of what is left is meant for a frame of 1/30 s.
void BodycountPerFrameShare(PPCRegister &share)
{
  share.f64 = float(1.0 - std::pow(1.0 - share.f64, bodycount::timing::ConsoleSteps()));
}

// The view's yaw keeps growing as the player turns round, the body's stays within half a turn:
// past that the body made whole extra turns every frame. With the step always 1/30 s they ended
// where they began. A measured step is never quite the one the physics takes next, so the body,
// and the camera with it, ended up a few percent of a turn off, in a random direction.
void BodycountShortestTurn(PPCRegister &turn)
{
  turn.f64 = float(std::remainder(turn.f64, 2.0 * std::numbers::pi));
}
