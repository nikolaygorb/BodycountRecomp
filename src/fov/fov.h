#pragma once

#include <cstdint>

namespace rex::ui
{
  class ImGuiDrawer;
} // namespace rex::ui

namespace bodycount::fov
{
  constexpr double kScaleMin = 0.75;
  constexpr double kScaleMax = 2.0;

  // How much the player's view is zoomed in: tan(fov / 2) now over the hip's (1 = not zoomed).
  double ZoomRatio(const uint8_t *base, uint32_t look_component);

  // The player camera's last horizontal FOV in degrees, before / after the scale (0 until the
  // first frame).
  float LastGameFov();
  float LastAppliedFov();

  // Registers the dialog hotkey (bind_fov_settings, default F6).
  void Init(rex::ui::ImGuiDrawer *drawer);

  bool IsOpen();

  // Closes the dialog. Must run while the ImGui drawer is still alive.
  void Shutdown();
} // namespace bodycount::fov
