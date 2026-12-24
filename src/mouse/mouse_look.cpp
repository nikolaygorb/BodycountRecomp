#include "mouse_look.h"

#include <imgui.h>

#include <rex/cvar.h>
#include <rex/input/mnk/mnk_input_driver.h>
#include <rex/logging.h>
#include <rex/ui/imgui_drawer.h>
#include <rex/ui/windowed_app_context.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

REXCVAR_DEFINE_BOOL(bodycount_mouse_look, true, "Mouse",
                    "Native mouse look: mouse motion turns the camera directly (1:1, no dead "
                    "zone, response curve or acceleration) instead of emulating the right stick. "
                    "Where the game's look update does not run (menus, cutscenes) the stick "
                    "emulation stays in charge. Needs mnk_mode and mnk_mouse")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_DOUBLE(bodycount_mouse_sensitivity, 2.0, "Mouse",
                      "Mouse look sensitivity: camera turn per mouse count = 0.022 deg x this "
                      "(as in Source games)")
    .range(0.01, 100.0)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_BOOL(bodycount_mouse_invert_x, false, "Mouse",
                    "Invert the horizontal mouse look axis (on top of the in-game option)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_BOOL(bodycount_mouse_invert_y, false, "Mouse",
                    "Invert the vertical mouse look axis (on top of the in-game option)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

namespace bodycount::mouse
{

  namespace
  {
    // If Consume() stops being called (the look hook doesn't run in this game
    // state: menu, cutscene...) the pointer must not stay hidden and
    // locked with nothing consuming its motion.
    constexpr std::chrono::milliseconds kConsumerTimeout{300};
    constexpr std::chrono::milliseconds kWatchdogPeriod{33};

    // After asking mnk to let go: never engage before the short one (a capture
    // update may already be queued on its side), and stop waiting for it to
    // release after the long one.
    constexpr std::chrono::milliseconds kHandoffMin{50};
    constexpr std::chrono::milliseconds kHandoffMax{300};

    constexpr double kRadiansPerDegree = std::numbers::pi / 180.0;
    constexpr double kDegreesPerCount = 0.022;

    // Guards against a stalled frame or a pointer teleport turning into one
    // huge snap: no single Consume() turns the camera by more than this.
    constexpr double kMaxRadiansPerCall = 1.5;

    void ReleaseCapture(rex::ui::Window &window, rex::ui::Window::CursorVisibility cursor)
    {
      window.SetRelativeMouseMode(false);
      window.ReleaseMouse();
      window.SetCursorVisibility(cursor);
    }
  } // namespace

  MouseLook &MouseLook::Get()
  {
    static MouseLook instance;
    return instance;
  }

  MouseLook::~MouseLook()
  {
    StopWatchdog();
  }

  void MouseLook::Attach(rex::ui::Window *window, rex::ui::ImGuiDrawer *imgui,
                         std::function<bool()> overlay_open)
  {
    if (!window)
    {
      return;
    }
    {
      std::lock_guard lock(mu_);
      if (window_)
      {
        return; // already attached
      }
      window_ = window;
      ui_ = &window->app_context();
      imgui_ = imgui;
      overlay_open_ = std::move(overlay_open);
      // Assumed focused until told otherwise, like the mnk driver does: the
      // window may not report its state yet and a focus event may never come.
      has_focus_ = true;
      watchdog_stop_ = false;
      SampleOverlayLocked();
    }
    window->AddInputListener(this, 0);
    window->AddListener(this);
    watchdog_ = std::thread([this] { WatchdogLoop(); });
  }

  bool MouseLook::RefreshMenuPointer()
  {
    UiTask task;
    {
      std::lock_guard lock(mu_);
      if (!window_ || !has_focus_ || overlay_wants_mouse_)
        return false;
      menu_pointer_until_ = Clock::now() + kConsumerTimeout;
      task = BeginReleaseLocked();
      SetMnkMouseLocked();
    }
    Post(std::move(task));
    return true;
  }

  void MouseLook::ReleaseMenuPointer()
  {
    std::lock_guard lock(mu_);
    if (menu_pointer_until_ == Clock::time_point{})
      return;
    menu_pointer_until_ = {};
    SetMnkMouseLocked();
  }

  void MouseLook::SetMnkMouseLocked()
  {
    rex::input::mnk::SetMouseLookActive(phase_ == Phase::kIdle && menu_pointer_until_ == Clock::time_point{});
  }

  void MouseLook::OnMouseMove(rex::ui::MouseEvent &e)
  {
    std::lock_guard lock(mu_);
    if (phase_ != Phase::kEngaged)
    {
      return;
    }
    pending_dx_ += e.dx();
    pending_dy_ += e.dy();
  }

  void MouseLook::OnLostFocus(rex::ui::UISetupEvent &)
  {
    UiTask task;
    {
      std::lock_guard lock(mu_);
      has_focus_ = false;
      task = BeginReleaseLocked();
      menu_pointer_until_ = {};
      SetMnkMouseLocked();
    }
    Post(std::move(task));
  }

  void MouseLook::OnGotFocus(rex::ui::UISetupEvent &)
  {
    std::lock_guard lock(mu_);
    has_focus_ = true;
  }

  void MouseLook::Detach()
  {
    rex::ui::Window *window;
    bool captured;
    rex::ui::Window::CursorVisibility cursor;
    {
      std::lock_guard lock(mu_);
      window = std::exchange(window_, nullptr);
      if (!window)
        return;
      captured = std::exchange(captured_, false);
      cursor = saved_cursor_;
      phase_ = Phase::kIdle;
      menu_pointer_until_ = {};
      ui_ = nullptr;
      imgui_ = nullptr;
      overlay_open_ = {};
      overlay_wants_mouse_ = false;
      SetMnkMouseLocked();
    }
    StopWatchdog();
    window->RemoveInputListener(this);
    window->RemoveListener(this);
    if (captured)
      ReleaseCapture(*window, cursor);
  }

  void MouseLook::SampleOverlayLocked()
  {
    if (!window_)
      return;
    // Both the app's overlay pointers and ImGui belong to the UI thread.
    overlay_wants_mouse_ = overlay_open_() || imgui_->GetIO().WantCaptureMouse;
    cursor_visible_ = window_->GetCursorVisibility() != rex::ui::Window::CursorVisibility::kHidden;
  }

  MouseLook::UiTask MouseLook::BeginEngageLocked()
  {
    phase_ = Phase::kEngaging;
    return [this]
    {
      rex::ui::Window *window = nullptr;
      {
        std::lock_guard lock(mu_);
        if (phase_ != Phase::kEngaging)
        {
          return; // released again before this ran
        }
        SampleOverlayLocked();
        if (overlay_wants_mouse_)
        {
          phase_ = Phase::kIdle;
          SetMnkMouseLocked();
          return;
        }
        window = window_;
      }
      if (!window)
      {
        return;
      }

      // Window state is touched on the UI thread only, and outside the lock.
      const auto visibility = window->GetCursorVisibility();
      const auto restore_to = visibility == rex::ui::Window::CursorVisibility::kHidden
                                  ? rex::ui::Window::CursorVisibility::kVisible
                                  : visibility;
      window->SetCursorVisibility(rex::ui::Window::CursorVisibility::kHidden);
      window->CaptureMouse();
      if (!window->SetRelativeMouseMode(true))
      {
        REXLOG_WARN("bodycount_mouse_look: this window backend has no pointer lock, mouse motion is "
                    "taken from raw pointer deltas without re-centering");
      }

      std::lock_guard lock(mu_);
      captured_ = true;
      saved_cursor_ = restore_to;
      pending_dx_ = pending_dy_ = 0.0;
      // A release posted meanwhile keeps its phase and undoes the capture.
      if (phase_ == Phase::kEngaging)
      {
        phase_ = Phase::kEngaged;
      }
    };
  }

  MouseLook::UiTask MouseLook::BeginReleaseLocked()
  {
    if (phase_ == Phase::kIdle || phase_ == Phase::kReleasing)
    {
      return {};
    }
    phase_ = Phase::kReleasing;
    return [this]
    {
      rex::ui::Window *window = nullptr;
      bool captured = false;
      auto restore_to = rex::ui::Window::CursorVisibility::kVisible;
      {
        std::lock_guard lock(mu_);
        window = window_;
        captured = captured_;
        restore_to = saved_cursor_;
      }
      if (captured && window)
        ReleaseCapture(*window, restore_to);
      {
        std::lock_guard lock(mu_);
        captured_ = false;
        pending_dx_ = pending_dy_ = 0.0;
        phase_ = Phase::kIdle;
        SetMnkMouseLocked();
      }
    };
  }

  void MouseLook::Post(UiTask task)
  {
    if (!task)
    {
      return;
    }
    rex::ui::WindowedAppContext *ui;
    {
      std::lock_guard lock(mu_);
      ui = ui_;
    }
    if (ui && ui->CallInUIThreadDeferred(std::move(task)))
    {
      return;
    }
    // No UI thread to run it on (shutting down): there is no window state left
    // worth undoing, just give the mouse back to mnk.
    {
      std::lock_guard lock(mu_);
      phase_ = Phase::kIdle;
      captured_ = false;
      menu_pointer_until_ = {};
      SetMnkMouseLocked();
    }
  }

  void MouseLook::StopWatchdog()
  {
    {
      std::lock_guard lock(mu_);
      watchdog_stop_ = true;
    }
    watchdog_cv_.notify_all();
    if (watchdog_.joinable())
      watchdog_.join();
  }

  void MouseLook::WatchdogLoop()
  {
    std::unique_lock lock(mu_);
    while (!watchdog_stop_)
    {
      watchdog_cv_.wait_for(lock, kWatchdogPeriod);
      if (watchdog_stop_)
      {
        break;
      }
      if (menu_pointer_until_ != Clock::time_point{} && Clock::now() >= menu_pointer_until_)
      {
        menu_pointer_until_ = {};
        SetMnkMouseLocked();
      }
      if (ui_ && has_focus_ && !overlay_sample_pending_)
      {
        auto *ui = ui_;
        overlay_sample_pending_ = true;
        lock.unlock();
        const bool posted = ui->CallInUIThreadDeferred([this] {
          std::lock_guard lock(mu_);
          overlay_sample_pending_ = false;
          SampleOverlayLocked();
        });
        lock.lock();
        if (!posted)
          overlay_sample_pending_ = false;
      }
      if (phase_ != Phase::kIdle && phase_ != Phase::kReleasing &&
          Clock::now() - last_consume_ > kConsumerTimeout)
      {
        UiTask task = BeginReleaseLocked();
        lock.unlock();
        Post(std::move(task));
        lock.lock();
      }
    }
  }

  std::optional<Turn> MouseLook::Consume()
  {
    UiTask task;
    std::optional<Turn> result;
    {
      std::lock_guard lock(mu_);
      const auto now = Clock::now();
      last_consume_ = now;

      const bool want =
          REXCVAR_GET(bodycount_mouse_look) && window_ && has_focus_ &&
          menu_pointer_until_ == Clock::time_point{} && !overlay_wants_mouse_;
      if (!want)
      {
        task = BeginReleaseLocked();
      }
      else
      {
        switch (phase_)
        {
        case Phase::kIdle:
          // Claim: mnk stops mapping the mouse to the stick and releases its
          // own capture on its next poll.
          phase_ = Phase::kHandoff;
          SetMnkMouseLocked();
          handoff_since_ = now;
          break;

        case Phase::kHandoff:
        {
          const auto waited = now - handoff_since_;
          if (waited >= kHandoffMin && (cursor_visible_ || waited >= kHandoffMax))
          {
            task = BeginEngageLocked();
          }
          break;
        }

        case Phase::kEngaging:
        case Phase::kReleasing:
          break;

        case Phase::kEngaged:
          result = TakeTurnLocked();
          break;
        }
      }
    }
    Post(std::move(task));
    return result;
  }

  Turn MouseLook::TakeTurnLocked()
  {
    const double dx = pending_dx_;
    const double dy = pending_dy_;
    pending_dx_ = pending_dy_ = 0.0;

    const double radians_per_count =
        REXCVAR_GET(bodycount_mouse_sensitivity) * kDegreesPerCount * kRadiansPerDegree;
    const double x_sign = REXCVAR_GET(bodycount_mouse_invert_x) ? -1.0 : 1.0;
    // Pointer y grows downward, stick y grows upward.
    const double y_sign = REXCVAR_GET(bodycount_mouse_invert_y) ? 1.0 : -1.0;

    const double yaw = dx * radians_per_count * x_sign;
    const double pitch = dy * radians_per_count * y_sign;
    if (!std::isfinite(yaw) || !std::isfinite(pitch))
    {
      return Turn{0.0, 0.0};
    }
    return Turn{std::clamp(yaw, -kMaxRadiansPerCall, kMaxRadiansPerCall),
                std::clamp(pitch, -kMaxRadiansPerCall, kMaxRadiansPerCall)};
  }

} // namespace bodycount::mouse
