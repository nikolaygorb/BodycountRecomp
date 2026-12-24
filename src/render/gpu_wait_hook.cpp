#include <rex/cvar.h>
#include <rex/system/gpu_ring_wait.h>

REXCVAR_DEFINE_INT32(bodycount_gpu_wait_mode, 1, "Performance",
                     "Pause between polls while the game waits for free command-buffer space: "
                     "0 = busy spin (original), 1 = yield the core, 2 = sleep 200us, "
                     "3 = 64 CPU pauses (stays on the core, sees the free space soonest)")
    .range(0, 3)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

REX_GPU_RING_WAIT_HOOK(sub_822DAD40, REXCVAR_GET(bodycount_gpu_wait_mode))
