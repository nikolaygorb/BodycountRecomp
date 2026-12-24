#include "capture_listener.h"

#include <utility>

#include <rex/ui/keybinds.h>

namespace bodycount::settings::input
{
  using Key = rex::ui::VirtualKey;
  using Button = rex::ui::MouseEvent::Button;

  namespace
  {
    bool Modifier(Key key)
    {
      switch (key)
      {
      case Key::kShift:
      case Key::kLShift:
      case Key::kRShift:
      case Key::kControl:
      case Key::kLControl:
      case Key::kRControl:
      case Key::kMenu:
      case Key::kLMenu:
      case Key::kRMenu:
        return true;
      default:
        return false;
      }
    }
  } // namespace

  void CaptureListener::ResetPending()
  {
    candidate.clear();
    key = Key::kNone;
    button.reset();
  }

  void CaptureListener::ResetEvents()
  {
    swallowed_keys.clear();
    swallowed_buttons.clear();
  }

  void CaptureListener::Finish(std::optional<std::string> value)
  {
    if (!blocked)
      return;
    std::exchange(blocked, nullptr)->RemoveUIInputBlocker();
    result = CaptureResult{std::move(value)};
    ResetPending();
  }

  void CaptureListener::OnKeyDown(rex::ui::KeyEvent &event)
  {
    std::lock_guard lock(mutex);
    if (!blocked)
      return;
    event.set_handled(true);
    const auto pressed = event.virtual_key();
    if (event.prev_state())
      return;
    swallowed_keys.insert(pressed);
    if (pressed == Key::kEscape)
    {
      Finish(std::nullopt);
      return;
    }
    if (button || (key != Key::kNone && !Modifier(key)))
      return;
    auto name = rex::ui::VirtualKeyToString(pressed);
    if (name.empty())
      return;
    if (!Modifier(pressed))
    {
      if (event.is_shift_pressed())
        name = "Shift+" + name;
      if (event.is_alt_pressed())
        name = "Alt+" + name;
      if (event.is_ctrl_pressed())
        name = "Ctrl+" + name;
    }
    key = pressed;
    candidate = std::move(name);
  }

  void CaptureListener::OnKeyUp(rex::ui::KeyEvent &event)
  {
    std::lock_guard lock(mutex);
    const auto released = event.virtual_key();
    if (!swallowed_keys.erase(released))
      return;
    event.set_handled(true);
    if (blocked && key == released)
      Finish(std::move(candidate));
  }

  void CaptureListener::OnKeyChar(rex::ui::KeyEvent &event)
  {
    std::lock_guard lock(mutex);
    if (blocked || !swallowed_keys.empty())
      event.set_handled(true);
  }

  void CaptureListener::OnMouseDown(rex::ui::MouseEvent &event)
  {
    std::lock_guard lock(mutex);
    if (!blocked)
      return;
    event.set_handled(true);
    swallowed_buttons.insert(event.button());
    if (button || (key != Key::kNone && !Modifier(key)))
      return;
    switch (event.button())
    {
    case Button::kLeft:
      candidate = "LMB";
      break;
    case Button::kRight:
      candidate = "RMB";
      break;
    case Button::kMiddle:
      candidate = "MMB";
      break;
    case Button::kX1:
      candidate = "MB4";
      break;
    case Button::kX2:
      candidate = "MB5";
      break;
    default:
      return;
    }
    key = Key::kNone;
    button = event.button();
  }

  void CaptureListener::OnMouseUp(rex::ui::MouseEvent &event)
  {
    std::lock_guard lock(mutex);
    if (!swallowed_buttons.erase(event.button()))
      return;
    event.set_handled(true);
    if (blocked && button == event.button())
      Finish(std::move(candidate));
  }

  void CaptureListener::OnMouseMove(rex::ui::MouseEvent &event)
  {
    std::lock_guard lock(mutex);
    if (blocked)
      event.set_handled(true);
  }

  void CaptureListener::OnMouseWheel(rex::ui::MouseEvent &event)
  {
    std::lock_guard lock(mutex);
    if (!blocked)
      return;
    event.set_handled(true);
    if (!button && (key == Key::kNone || Modifier(key)) && event.scroll_y())
      Finish(event.scroll_y() > 0 ? "WheelUp" : "WheelDown");
  }

  void CaptureListener::OnLostFocus(rex::ui::UISetupEvent &)
  {
    std::lock_guard lock(mutex);
    Finish(std::nullopt);
    ResetEvents();
  }

  void CaptureListener::OnDestroying(rex::ui::UIEvent &)
  {
    std::lock_guard lock(mutex);
    Finish(std::nullopt);
    ResetEvents();
    window = nullptr;
  }
} // namespace bodycount::settings::input
