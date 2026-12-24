#pragma once

#include <rex/ui/window.h>
#include <rex/ui/window_listener.h>

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>

namespace rex::ui
{
  class ImGuiDrawer;
  class WindowedAppContext;
} // namespace rex::ui

namespace bodycount::mouse
{

  // Radians, in right stick terms.
  struct Turn
  {
    double yaw;   // + = mouse right (stick right)
    double pitch; // + = mouse up (stick up)
  };

  class MouseLook final : public rex::ui::WindowInputListener, public rex::ui::WindowListener
  {
  public:
    static MouseLook &Get();

    MouseLook(const MouseLook &) = delete;
    MouseLook &operator=(const MouseLook &) = delete;

    // Call once, after the main window has opened. The mouse is handed back
    // while an ImGui overlay wants it. overlay_open also keeps the pointer
    // free before ImGui requests it: a locked pointer cannot reach the
    // overlay to make it want the mouse.
    void Attach(rex::ui::Window *window, rex::ui::ImGuiDrawer *imgui,
                std::function<bool()> overlay_open);
    void Detach();

    // The menus' cursor, while a menu polls it: the pointer is free and mnk leaves the mouse
    // alone. False while an overlay wants the mouse. Lapses a moment after the last call.
    bool RefreshMenuPointer();
    void ReleaseMenuPointer();

    // Called by the look hook once per look update (guest thread). Drives the
    // hand-over from mnk and returns the mouse turn since the last call, or
    // nullopt while the pointer is not ours (yet, or bodycount_mouse_look is off).
    std::optional<Turn> Consume();

    // rex::ui::WindowInputListener
    void OnMouseMove(rex::ui::MouseEvent &e) override;

    // rex::ui::WindowListener
    void OnLostFocus(rex::ui::UISetupEvent &) override;
    void OnGotFocus(rex::ui::UISetupEvent &) override;
    void OnDestroying(rex::ui::UIEvent &) override { Detach(); }

  private:
    MouseLook() = default;
    ~MouseLook();

    enum class Phase
    {
      kIdle,      // mnk owns the mouse
      kHandoff,   // mnk told to let go, waiting for it to do so
      kEngaging,  // capture request posted to the UI thread
      kEngaged,   // pointer locked, deltas flowing
      kReleasing, // release request posted to the UI thread
    };

    using Clock = std::chrono::steady_clock;
    using UiTask = std::function<void()>;

    UiTask BeginReleaseLocked();
    UiTask BeginEngageLocked();
    Turn TakeTurnLocked();
    void SetMnkMouseLocked();
    void SampleOverlayLocked();

    // Call without mu_ held.
    void Post(UiTask task);

    void WatchdogLoop();
    void StopWatchdog();

    rex::ui::Window *window_ = nullptr;
    rex::ui::WindowedAppContext *ui_ = nullptr;
    rex::ui::ImGuiDrawer *imgui_ = nullptr;
    std::function<bool()> overlay_open_;

    mutable std::mutex mu_;
    Phase phase_ = Phase::kIdle;
    bool has_focus_ = true;
    bool overlay_wants_mouse_ = false;
    bool cursor_visible_ = true;
    bool overlay_sample_pending_ = false;
    // Set by the UI-thread engage task
    bool captured_ = false;
    rex::ui::Window::CursorVisibility saved_cursor_ = rex::ui::Window::CursorVisibility::kVisible;
    Clock::time_point handoff_since_{};
    Clock::time_point last_consume_{};
    Clock::time_point menu_pointer_until_{};

    double pending_dx_ = 0.0;
    double pending_dy_ = 0.0;

    std::thread watchdog_;
    std::condition_variable watchdog_cv_;
    bool watchdog_stop_ = false;
  };

} // namespace bodycount::mouse
