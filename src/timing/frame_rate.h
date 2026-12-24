#pragma once

#include <cstdint>

namespace bodycount::timing
{
  constexpr int32_t kConsoleFps = 30;
  constexpr int32_t kMaxFps = 240;

  // Before the runtime is set up: the GPU's vblank worker reads its rate once there.
  void InitializeFrameRate();

  // The game's step of this frame, in seconds and in the console's steps of 1/30 s.
  float GameDt();
  float ConsoleSteps();
} // namespace bodycount::timing
