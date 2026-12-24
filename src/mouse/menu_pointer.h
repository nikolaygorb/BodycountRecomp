#pragma once

#include <cstdint>
#include <optional>

namespace rex::ui
{
  class Window;
}

namespace bodycount::mouse
{
  enum class PointerAction
  {
    kMove,
    kClick,
    kBack,
    kStart,
    kUp,
    kDown,
    kLeft,
    kRight,
    kPrevious, // LB
    kNext,     // RB
  };

  struct PointerEvent
  {
    PointerAction action;
    // Of the menus' 16:9 picture, 0..1 from its top left corner; outside it when beyond.
    float x, y;
  };

  // Once the main window exists / before it goes.
  void AttachMenuPointer(rex::ui::Window *window);
  void DetachMenuPointer();

  // The next event for this menu screen, called once per menu update. While it is called the
  // cursor stays free; a moment after the last call the mouse goes back to mouse look / mnk.
  // A new screen drops what was queued for the previous one.
  std::optional<PointerEvent> NextMenuPointerEvent(uint32_t screen);
} // namespace bodycount::mouse
