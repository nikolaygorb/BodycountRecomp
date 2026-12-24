#pragma once

#include <mutex>
#include <optional>
#include <string>
#include <unordered_set>

#include <rex/input/input_system.h>
#include <rex/ui/window.h>
#include <rex/ui/window_listener.h>

#include "capture.h"

namespace bodycount::settings::input
{
  // `mutex` guards every member; the events arrive on the window's thread.
  class CaptureListener final : public rex::ui::WindowInputListener, public rex::ui::WindowListener
  {
  public:
    std::mutex mutex;
    rex::ui::Window *window = nullptr;
    rex::input::InputSystem *blocked = nullptr; // while capturing
    std::optional<CaptureResult> result;

    void ResetPending();
    void ResetEvents();
    void Finish(std::optional<std::string> value);

    void OnKeyDown(rex::ui::KeyEvent &event) override;
    void OnKeyUp(rex::ui::KeyEvent &event) override;
    void OnKeyChar(rex::ui::KeyEvent &event) override;
    void OnMouseDown(rex::ui::MouseEvent &event) override;
    void OnMouseUp(rex::ui::MouseEvent &event) override;
    void OnMouseMove(rex::ui::MouseEvent &event) override;
    void OnMouseWheel(rex::ui::MouseEvent &event) override;
    void OnLostFocus(rex::ui::UISetupEvent &) override;
    void OnDestroying(rex::ui::UIEvent &) override;

  private:
    std::string candidate;
    rex::ui::VirtualKey key = rex::ui::VirtualKey::kNone;
    std::optional<rex::ui::MouseEvent::Button> button;
    std::unordered_set<rex::ui::VirtualKey> swallowed_keys;
    std::unordered_set<rex::ui::MouseEvent::Button> swallowed_buttons;
  };
} // namespace bodycount::settings::input
