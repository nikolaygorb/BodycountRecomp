#include "capture.h"

#include <mutex>
#include <utility>

#include <rex/runtime.h>

#include "capture_listener.h"

namespace bodycount::settings::input
{
  namespace
  {
    // Above every other listener (the mouse pointer, mnk, mouse look): a capture sees all.
    constexpr int kListenerPriority = 1024;

    CaptureListener listener;
  } // namespace

  void Attach(rex::ui::Window *window)
  {
    if (!window)
      return;
    window->AddInputListener(&listener, kListenerPriority);
    window->AddListener(&listener);
    std::lock_guard lock(listener.mutex);
    listener.window = window;
  }

  void Detach()
  {
    rex::ui::Window *window;
    {
      std::lock_guard lock(listener.mutex);
      window = std::exchange(listener.window, nullptr);
      listener.Finish(std::nullopt);
      listener.ResetEvents();
    }
    if (!window)
      return;
    window->RemoveInputListener(&listener);
    window->RemoveListener(&listener);
  }

  bool Begin()
  {
    std::lock_guard lock(listener.mutex);
    if (!listener.window || listener.blocked)
      return false;
    auto *runtime = rex::Runtime::instance();
    auto *system =
        runtime ? dynamic_cast<rex::input::InputSystem *>(runtime->input_system()) : nullptr;
    if (!system)
      return false;
    listener.result.reset();
    listener.ResetPending();
    system->AddUIInputBlocker();
    listener.blocked = system;
    return true;
  }

  void Cancel()
  {
    std::lock_guard lock(listener.mutex);
    listener.Finish(std::nullopt);
  }

  std::optional<CaptureResult> Take()
  {
    std::lock_guard lock(listener.mutex);
    return std::exchange(listener.result, std::nullopt);
  }
} // namespace bodycount::settings::input
