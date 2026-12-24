# Settings

Two checked-in config files loaded automatically at startup:

| File | Covers |
|---|---|
| [`hardware.toml`](hardware.toml) | Renderer, window, vsync, resolution, debug, gameplay patches |
| [`mapping.toml`](mapping.toml) | Input backend, keyboard bindings, native mouse look |

Reference pages copied from the ReXGlue SDK (`thirdparty/rexglue-sdk/docs/`):

| File | Covers |
|---|---|
| [`faq.md`](faq.md) | Every SDK graphics option (SDK `graphics-options.md`) |
| [`split-screen.md`](split-screen.md) | Local players and their controllers |
| [`texture-replacement.md`](texture-replacement.md) | HD texture packs: dumping, making and loading a pack |

Flat `key = value` only — no `[Table]` headers (the loader reads root-level keys only).

Precedence: `--flag=value` > `REX_FLAG=value` > `settings/*.toml` > compiled default.

## `hardware.toml`

Main keys. "Value" is what the checked-in file sets; "Built-in default" is the compiled value used when the key is absent. Every ReXGlue (SDK) rendering option, with its values, is described in [`faq.md`](faq.md).

| Key | Value | Built-in default | Effect |
|---|---|---|---|
| `gpu_plugin` | `"native"` | `""` | GPU plugin: `"native"` (SDK native renderer, Vulkan only, draws without EDRAM emulation; early, see SDK `docs/gpu-plugins.md`) or `"xenos"` (Xenos GPU emulation on D3D12/Vulkan/D3D11, the fallback if something draws wrong). Empty disables GPU emulation |
| `graphics_backend` | `"vulkan"` | `"any"` | `"any"` (D3D12 on Windows, Vulkan on Linux), `"d3d12"`, `"vulkan"`, `"d3d11"` (experimental, Windows only, for GPUs without D3D12/Vulkan; never picked by `"any"`). An unavailable backend falls back to `"any"` with a warning. `vulkan_*` keys only apply on Vulkan, `d3d12_*` only on D3D12, `d3d11_*` only on D3D11 |
| `vsync` | `true` | `true` | Paces the game to the display |
| `resolution_scale` | `2` | `1` | Renders at a multiple of the original resolution |
| `present_effect` | `"bilinear"` | `"bilinear"` | Output scaling: `bilinear`, `cas`, `fsr`, `nis` (Vulkan only). `present_fsr_*` apply to `fsr`, `present_cas_additional_sharpness` only to `cas`. `present_fsr_quality_mode` exists only in builds with `REXGLUE_ENABLE_FIDELITYFX=ON` (off here: the file's `"auto"` line is ignored with a warning) |
| `native_resolution_scale` | `2.00` | `0` (= `resolution_scale`) | Native renderer only: render scale `1`–`4` in steps of `0.25` (1.5 = 1080p from the game's 720p), instead of `resolution_scale`. Read at start |
| `present_dither` | `true` | `false` | Dithers the final image; removes banding in skies and gradients |
| `swap_post_effect` | `"none"` | `"none"` | Anti-aliasing on the game image: `none`, `fxaa`, `fxaa_extreme`, `smaa` |
| `async_shader_compilation` | `true` | `true` | Compile shaders off the render thread |
| `native_2x_msaa` | `false` | `true` | Native 2x MSAA for games that use 2x MSAA |
| `anisotropic_override` | `5` | `3` | Anisotropic filtering: `-1` no override, `0` off, `1`–`5` = 1x, 2x, 4x, 8x, 16x |
| `texture_cache_memory_limit_soft` / `_hard` | not in the file | `384` / `768` | Texture cache limits in MB; raise them at high `resolution_scale` if textures reload often |
| `clear_memory_page_state` | not in the file | `false` | Fixes stale textures in games that read back GPU writes, at a large upload cost |
| `readback_memexport` / `readback_memexport_fast` | `false` / `false` | `true` / `true` | Copy shader memory writes back to the CPU (fast double-buffered path) |
| `readback_resolve` | `"none"` | `"none"` | Copy render-to-texture results back to the CPU: `none`, `fast`, `some`, `full`. The legacy `d3d12_readback_resolve` in the file is ignored while this is set |
| `shared_memory_skip_unchanged_uploads` | `true` | `false` | D3D12/Vulkan: don't re-upload 4 KB pages whose bytes are unchanged |
| `shared_memory_hot_index_pages` | not in the file | `false` | Index data the game rewrites every frame is no longer write-protected; it is compared with its last upload instead. Less CPU per draw in busy scenes. Read at start |
| `async_depth_only_pipelines` | `true` | `false` | With `async_shader_compilation`, also build depth-only pipelines (shadows) in the background; shadows can be missing for a moment when one is new |
| `depth_bias_shader_offset` | `true` | `false` | Applies depth bias in the shader (fixes flickering decals/shadows) |
| `gpu_allow_invalid_fetch_constants` | `true` | `false` | Draw even with broken vertex/texture descriptors instead of skipping the draw |
| `vulkan_allow_present_mode_mailbox` / `_immediate` / `_fifo_relaxed` / `_fifo_latest_ready` | `true` / not in the file / `false` / `true` | `true` / `true` / `true` / `false` | Which Vulkan present modes may be used |
| `vulkan_max_frames_in_flight` | not in the file | `0` (= 3) | Frames the CPU may queue ahead of the GPU on Vulkan and the native renderer; lower = less input latency |
| `vulkan_device` | `-1` | `-1` | Vulkan GPU by device index, `-1` auto (also the native renderer) |
| `vulkan_hoist_shared_memory_uploads` | `true` | `false` | Vulkan: upload rewritten vertex/index data before the current batch of draws |
| `vulkan_resolve_into_textures` / `d3d11_resolve_into_textures` | `true` / `false` | `false` | At `resolution_scale = 1` only: copy resolved surfaces straight into their textures. No effect at the file's `resolution_scale = 2` |
| `d3d11_adapter` / `d3d11_debug` | `-1` / `false` | `-1` / `false` | D3D11 GPU (DXGI index, `-1` auto, `-2` WARP) and debug layer |
| `window_width` / `window_height` | `1920` / `1080` | `0` (title's own) | Host window size; overrides the window size from `resolution` |
| `fullscreen` | `true` | `true` | Host fullscreen |
| `resolution` | `"1920x1080"` | `""` | Sets both the console video mode the game sees and the window size |
| `present_letterbox` | `true` | `true` | Letterbox instead of stretch |
| `display_aspect` | `"auto"` | `"original"` | Ultrawide (SDK setting, launcher): `auto` follows the window's or monitor's shape, so a 21:9 or 32:9 resolution shows more at the sides instead of black bars; `original` keeps 16:9; or a ratio such as `21:9`, `43:18`, `32:9`. Limited to 16:9-32:9. Changes while the game runs |
| `d3d12_queue_priority` | `2` | `1` | GPU queue priority: `0` normal, `1` high, `2` realtime (may need administrator rights) |
| `d3d12_break_on_error` / `d3d12_break_on_warning` | `false` | `false` | Only with `d3d12_debug = true` (D3D12 debug layer; not in the file, leave off) |
| `depth_float24_convert_in_pixel_shader` | not in the file | `false` | Exact 24-bit float depth in the pixel shader (also the native renderer). The game no longer turns it on by itself on Vulkan; set it here if Z-fighting shows |
| `depth_float24_round` | not in the file | `false` | Round instead of truncate to 24-bit float depth |
| `log_level` | `"info"` | `"info"` | `trace`, `debug`, `info`, `warn`, `error`, `critical`, `off` |
| `perf_log_csv` | commented out | `""` | Per-frame metrics CSV; builds with performance counters only (not Release) |
| `frame_stats_interval` | commented out | `0` | Every N seconds logs fps and frame-time percentiles, the renderer's draw and GPU times and uploads; `0` off |
| `dev_debug_runtime` | `false` | `false` | Enable runtime debug tools (stub sweep, missing function scan) |
| `unregistered_function_log` | `"unregistered_functions.txt"` | `""` | Appends each guest address called without a recompiled function to this file, as a `[functions]` entry for the project config |
| `trace_gpu_prefix` | `"traces"` | `""` | Folder for GPU frame traces (recorded with `bind_gpu_trace`); empty turns recording off |
| `bodycount_target_fps` | `60` | `60` | Frame-rate cap, 30 (console) to 240. The game steps by 1/30 s a frame; above 30 the step follows the real frame time, so its speed stays the same. Sets `guest_vblank_rate`. [`src/timing/frame_rate.cpp`](../src/timing/frame_rate.cpp) |
| `bodycount_skip_intro` | `true` | `true` | Skips the logo videos at start |
| `bodycount_fov_scale` | `1.0` | `1.0` | The player camera's view size times this, `0.75`–`2.0`. Aiming keeps its zoom. F6 changes it in game. [`src/fov/fov_hook.cpp`](../src/fov/fov_hook.cpp) |
| `bodycount_draw_distance` | `2.0` | `2.0` | How far away objects are drawn and keep their detailed models, times the original distance, `1.0`–`8.0`. Above `4` little is added. [`src/render/draw_distance.cpp`](../src/render/draw_distance.cpp) |
| `bodycount_gpu_wait_mode` | `1` | `1` | Wait for the GPU: `0` busy spin (original), `1` yield, `2` sleep 200 µs, `3` 64 CPU pauses |
| `user_language` | `1` | `1` | Game language: `1` English, `3` German, `4` French, `5` Spanish, `6` Italian; others fall back to English. [`src/platform/language_hook.cpp`](../src/platform/language_hook.cpp). Restart after changing it |
| `max_local_users` | `2` | `1` | Local players that can be signed in, see [`split-screen.md`](split-screen.md) |

Unknown keys (not defined by the SDK or the title in this build) are ignored with a `Config: unknown cvar` warning in the log. A line that is not valid TOML makes the loader skip the whole file (`Failed to parse config` in the log).

## `mapping.toml`

| Key | Default | Effect |
|---|---|---|
| `input_backend` | `"sdl"` | `"sdl"`, `"xinput"`, or `"nop"` |
| `hid_mappings_file` | `"gamecontrollerdb.txt"` | Extra SDL gamepad mappings, or `""` to skip |
| `guide_button` | `true` | Route Guide/PS button to guest |
| `mnk_mode` | `true` | Keyboard-as-controller, merged with any physical pad |
| `mnk_mouse` | `true` | Route mouse to right stick |
| `mnk_sensitivity` | `5.0` | Mouse sensitivity (`0.01`–`10.0`). With `bodycount_mouse_look` on it only applies where native mouse look doesn't run (menus, cutscenes) |
| `bodycount_mouse_look` | `true` | Native mouse look: the mouse turns the player's view directly, skipping the stick's dead zone, curve, acceleration and turn speed. [`src/mouse/mouse_look_hook.cpp`](../src/mouse/mouse_look_hook.cpp). Needs `mnk_mode` and `mnk_mouse` |
| `bodycount_mouse_sensitivity` | `2.0` | Native mouse look: turn per mouse count = 0.022° × this (`0.01`–`100.0`) |
| `bodycount_mouse_invert_x` / `bodycount_mouse_invert_y` | `false` | Invert native mouse look axes |
| `bodycount_mouse_zoom_scaling` | `true` | Scale mouse look with the field of view while aiming |
| `bodycount_mouse_zoom_sensitivity` | `1.0` | Extra factor while aiming (`0.01`–`10.0`) |
| `bodycount_mouse_menu_pointer` | `true` | Mouse in menus: point and left-click selects, right-click goes back, middle-click is Start, the wheel moves up / down (Shift: left / right), side buttons are LB / RB. [`src/mouse/menu_hook.cpp`](../src/mouse/menu_hook.cpp) |
| `bind_fov_settings` | `"F6"` | Toggle the field of view slider |

Keyboard bindings (`keybind_a`, `keybind_lstick_up`, ...) have sensible WASD-style defaults in the file. Rebind any of them the same way; besides keys they take `LMB`, `RMB`, `MMB`, the side buttons `MB4` / `MB5` and the wheel `WheelUp` / `WheelDown`. The file differs from the SDK's compiled defaults on four keys: X = `Q`, Y = `E` (SDK: `L`, `P`), left trigger = `I,RMB`, right trigger = `O,LMB` (SDK: `Q,I`, `E,O`).

## Caveats

- The in-game Settings overlay's "Save to config" writes to `hardware.toml` — `git checkout -- settings/hardware.toml` reverts it.
- The launcher (`bodycountrecomp_launcher`) edits `hardware.toml` and `mapping.toml` in place on Save/Play (only the changed lines; comments and order stay). Its pages and rows come from [`../launcher/launcher.toml`](../launcher/launcher.toml) on top of the SDK's `common.toml`.
- Engine hotkeys (console/debug/achievements toggles) are registered after these files load — rebind them from the in-game overlay instead.
