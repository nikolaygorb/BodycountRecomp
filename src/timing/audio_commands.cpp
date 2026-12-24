#include <mutex>

#include <rex/hook.h>

REX_EXTERN(__imp__sub_82738FC8);
REX_EXTERN(__imp__sub_827409F0);

namespace
{
  constexpr uint32_t kCommandsReady = 0x8324CF23; // u8

  // Held while a ready queue is run. The callback must not wait for it: XAudio's lock is taken
  // there, and the commands need that lock.
  std::mutex g_commands_mutex;

  thread_local bool t_in_callback = false;
} // namespace

// Runs the queued commands and empties the queue.
REX_HOOK_RAW(sub_82738FC8)
{
  if (!t_in_callback)
  {
    // The queue is full: its writer empties it.
    __imp__sub_82738FC8(ctx, base);
    return;
  }
  const std::unique_lock lock(g_commands_mutex, std::try_to_lock);
  // The update may have run them since the callback looked.
  if (lock && base[kCommandsReady])
  {
    __imp__sub_82738FC8(ctx, base);
  }
}

// XAudio's processing callback.
REX_HOOK_RAW(sub_827409F0)
{
  t_in_callback = true;
  __imp__sub_827409F0(ctx, base);
  t_in_callback = false;
}

// The update's wait for the callback. The queue's writer has finished by now.
REX_HOOK_RAW(sub_827393F0)
{
  const std::lock_guard lock(g_commands_mutex);
  if (base[kCommandsReady])
  {
    PPCContext call = ctx;
    __imp__sub_82738FC8(call, base);
  }
}
