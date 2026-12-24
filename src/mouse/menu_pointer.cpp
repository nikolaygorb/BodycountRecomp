#include "menu_pointer.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <utility>

#include <rex/cvar.h>
#include <rex/ui/display_aspect.h>
#include <rex/ui/virtual_key.h>
#include <rex/ui/window.h>
#include <rex/ui/window_listener.h>

#include "../render/aspect_ratio.h"
#include "mouse_look.h"

REXCVAR_DEFINE_BOOL(bodycount_mouse_menu_pointer, true, "Mouse",
                    "Mouse in menus: point at an entry and left-click to select it, right-click goes "
                    "back, middle-click is Start, the wheel moves up / down (Shift: left / right), "
                    "side buttons are LB / RB")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

namespace bodycount::mouse
{
  namespace
  {
    using Button = rex::ui::MouseEvent::Button;
    using Clock = std::chrono::steady_clock;
    constexpr auto kEventLifetime = std::chrono::milliseconds(300);
    constexpr size_t kQueueLimit = 32;
    // Above mnk (0) and mouse look (0): mnk's fire / aim binds don't see clicks in menus.
    // Below the key capture of the bindings (1024).
    constexpr int kListenerPriority = 512;

    constexpr double kPictureAspect = 16.0 / 9.0;

    struct QueuedEvent
    {
      PointerEvent event;
      Clock::time_point time;
    };

    class Pointer final : public rex::ui::WindowInputListener, public rex::ui::WindowListener
    {
    public:
      std::mutex mutex;
      rex::ui::Window *window = nullptr;
      uint32_t screen = 0;
      std::deque<QueuedEvent> events;
      Clock::time_point last_poll{};

      void Reset()
      {
        screen = 0;
        events.clear();
        MouseLook::Get().ReleaseMenuPointer();
      }

      void OnKeyDown(rex::ui::KeyEvent &event) override { Modifier(event, true); }
      void OnKeyUp(rex::ui::KeyEvent &event) override { Modifier(event, false); }

      void OnMouseMove(rex::ui::MouseEvent &event) override
      {
        std::lock_guard lock(mutex);
        if (Active())
          Push(PointerAction::kMove, event);
      }

      void OnMouseDown(rex::ui::MouseEvent &event) override
      {
        std::lock_guard lock(mutex);
        if (!Active())
          return;
        switch (event.button())
        {
        case Button::kLeft:
          left = true;
          break;
        case Button::kRight:
          right = true;
          break;
        case Button::kMiddle:
          Push(PointerAction::kStart, event);
          break;
        case Button::kX1:
          Push(PointerAction::kPrevious, event);
          break;
        case Button::kX2:
          Push(PointerAction::kNext, event);
          break;
        default:
          return;
        }
        event.set_handled(true);
      }

      // Left and right act on release: the press that opens the game world must not reach mnk's
      // fire / aim binds as a held button.
      void OnMouseUp(rex::ui::MouseEvent &event) override
      {
        std::lock_guard lock(mutex);
        const auto button = event.button();
        if ((button == Button::kLeft && std::exchange(left, false)) ||
            (button == Button::kRight && std::exchange(right, false)))
        {
          if (Active())
            Push(button == Button::kLeft ? PointerAction::kClick : PointerAction::kBack, event);
          event.set_handled(true);
        }
        else if (button == Button::kMiddle || button == Button::kX1 || button == Button::kX2)
        {
          if (Active())
            event.set_handled(true);
        }
      }

      void OnMouseWheel(rex::ui::MouseEvent &event) override
      {
        std::lock_guard lock(mutex);
        if (!Active() || !event.scroll_y())
          return;
        const int steps =
            std::clamp(event.scroll_y() / int(rex::ui::MouseEvent::kScrollPerDetent), -8, 8);
        const bool up = event.scroll_y() > 0;
        const auto action = shift ? (up ? PointerAction::kLeft : PointerAction::kRight)
                                  : (up ? PointerAction::kUp : PointerAction::kDown);
        for (int step = 0; step < std::max(1, std::abs(steps)); ++step)
          Push(action, event);
        event.set_handled(true);
      }

      void OnLostFocus(rex::ui::UISetupEvent &) override
      {
        std::lock_guard lock(mutex);
        Reset();
        left = right = shift = false;
      }

      void OnDestroying(rex::ui::UIEvent &) override
      {
        std::lock_guard lock(mutex);
        Reset();
        window = nullptr;
        left = right = shift = false;
      }

    private:
      bool left = false, right = false, shift = false;

      bool Active() const
      {
        return window && window->HasFocus() && screen && Clock::now() - last_poll < kEventLifetime &&
               REXCVAR_GET(bodycount_mouse_menu_pointer);
      }

      void Modifier(const rex::ui::KeyEvent &event, bool down)
      {
        using Key = rex::ui::VirtualKey;
        const auto key = event.virtual_key();
        if (key == Key::kShift || key == Key::kLShift || key == Key::kRShift)
        {
          std::lock_guard lock(mutex);
          shift = down;
        }
      }

      void Push(PointerAction action, const rex::ui::MouseEvent &event)
      {
        const double width = window->GetActualPhysicalWidth();
        const double height = window->GetActualPhysicalHeight();
        if (width <= 0 || height <= 0)
          return;
        // The picture fills the window, or keeps its shape with bars (present_letterbox).
        const auto frame = rex::ui::display_aspect::GetTitleFrameAspect();
        const double shape = frame.valid() ? frame.value() : kPictureAspect;
        const bool letterbox = rex::cvar::Query<bool>("present_letterbox");
        const double image_height = letterbox ? std::min(height, width / shape) : height;
        // The menus take the middle of a wider picture.
        const double image_width =
            (letterbox ? image_height * shape : width) * bodycount::aspect::DesignShare();
        const QueuedEvent sample{
            {action, float((event.x() - (width - image_width) / 2) / image_width),
             float((event.y() - (height - image_height) / 2) / image_height)},
            Clock::now()};
        if (action == PointerAction::kMove && !events.empty() &&
            events.back().event.action == PointerAction::kMove)
          events.back() = sample;
        else if (events.size() < kQueueLimit)
          events.push_back(sample);
      }
    } pointer;
  } // namespace

  void AttachMenuPointer(rex::ui::Window *window)
  {
    if (!window)
      return;
    {
      std::lock_guard lock(pointer.mutex);
      pointer.window = window;
    }
    window->AddInputListener(&pointer, kListenerPriority);
    window->AddListener(&pointer);
  }

  void DetachMenuPointer()
  {
    rex::ui::Window *window;
    {
      std::lock_guard lock(pointer.mutex);
      pointer.Reset();
      window = std::exchange(pointer.window, nullptr);
    }
    if (!window)
      return;
    window->RemoveInputListener(&pointer);
    window->RemoveListener(&pointer);
  }

  std::optional<PointerEvent> NextMenuPointerEvent(uint32_t screen)
  {
    std::lock_guard lock(pointer.mutex);
    if (!pointer.window || !REXCVAR_GET(bodycount_mouse_menu_pointer) ||
        !MouseLook::Get().RefreshMenuPointer())
    {
      pointer.Reset();
      return std::nullopt;
    }
    if (std::exchange(pointer.screen, screen) != screen)
      pointer.events.clear();

    const auto now = Clock::now();
    pointer.last_poll = now;
    while (!pointer.events.empty())
    {
      const QueuedEvent next = pointer.events.front();
      pointer.events.pop_front();
      if (now - next.time < kEventLifetime)
        return next.event;
    }
    return std::nullopt;
  }
} // namespace bodycount::mouse
