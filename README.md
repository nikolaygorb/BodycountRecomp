# BodycountRecomp

<div align="center">
  <img src="assets/icon.png" alt="BodycountRecomp" width="480">
</div>

A static recompilation of [**Bodycount**](https://en.wikipedia.org/wiki/Bodycount_(video_game)) (Codemasters Guildford, 2011, Xbox 360) to native x86-64 for Windows and Linux, built on the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

> This project is not affiliated with Microsoft or Codemasters. It contains no game files: you need your own legally owned copy of the game.

## Status

**Finished.** Menus, videos and gameplay work.

## Mods

- **Frame rate**: runs the game at 30-240 FPS (as cap) at its original speed. What the game counted in frames (particles, weapon bob, crosshair spread) follows time instead.
- **Draw distance**: draws objects and their detailed models up to 8 times further away.
- **Ultrawide**: sides on 21:9 and 32:9 screens;
- **Field of view slider**: press **F6** in game. Use Save to config in the F4 Settings overlay to keep the value.
- **Mouse look**: the mouse turns the view directly, with adjustable sensitivity and inversion.
- **Mouse in menus**: in the main and pause menus, left-click selects, right-click goes back and the wheel moves the selection.
- **PC Settings**: **Options > PC Settings** in the main and pause menus edits display, graphics, controls, key bindings and game settings. **Apply** saves them to the files the launcher uses; `*` marks settings that need a restart.
- **Exit Game**: an entry in the main menu that closes the game.

## Project completion

The project has reached its intended final state and is playable from start to finish.

As a personal hobby project, it is maintained on a best-effort basis, with fixes and improvements made as time permits.

Bug reports are welcome. Please follow the README instructions before reporting an issue and include relevant logs, reproduction steps, and system specifications. Individual technical support is not provided.

## Required game copy

Retail Xbox 360 disc of **Bodycount**, this exact release (addresses are hardcoded):

| | |
|---|---|
| Title ID | `434D0839` |
| Media ID | `41DAC51E` |

## Game data installation

1. Verify your own legal copy of game by [ABGX360](https://github.com/BakasuraRCE/abgx360) with provided hashes.
2. Extract the Xbox 360 ISO with [extract-xiso](https://github.com/XboxDev/extract-xiso/releases) `-x disk.iso`, then copy the contents into `assets/` (gitignored), so `default.xex` sits at `assets/default.xex` alongside the rest of the disc's files.

## Build and run

Requires CMake 3.25+, Ninja and Clang/LLVM (clang-cl works too). The SDK is built from the submodule, and `default.xex` is recompiled into `generated/` during the build.

```bash
git clone --recurse-submodules <repo-url>
cmake --preset win-amd64-relwithdebinfo        # or linux-amd64-relwithdebinfo
cmake --build out/build/win-amd64-relwithdebinfo
out/build/win-amd64-relwithdebinfo/bodycountrecomp_launcher.exe   # or bodycountrecomp.exe directly
```

Logs go to `out/build/<preset>/logs/`.

### Launcher

`bodycountrecomp_launcher` is built next to the game (SDK launcher, page from [`launcher/launcher.toml`](launcher/launcher.toml)): pick the main settings, press Play. It edits `settings/hardware.toml` and `settings/mapping.toml` in place, so starting `bodycountrecomp` directly uses the same settings. Bodycount's own page: frame-rate limit, draw distance, skip intro, field of view, mouse look, mouse in menus, GPU wait.

## Configuration

`settings/hardware.toml` (rendering, performance, frame rate, field of view, language, split-screen players) and `settings/mapping.toml` (input) load automatically; CLI flags and `REX_*` environment variables override them. See [`settings/README.md`](settings/README.md); every SDK graphics option is described in [`settings/faq.md`](settings/faq.md).

Renderers (`gpu_plugin`): **native** (`rexgpu-native`, checked-in default) draws the game's commands directly with Vulkan, without emulating the EDRAM: faster on the GPU, early (fractional scales with `native_resolution_scale`). **xenos** (`rexgpu-xenos`) is the Xbox 360 GPU emulation, the most compatible path, with the backends Direct3D 12 (Windows default), Vulkan (Windows, Linux) and an experimental Direct3D 11 (Windows, `graphics_backend = "d3d11"` only). Both plugins are staged next to the exe.

## Credits

[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) · [xenia](https://github.com/xenia-project/xenia) / [xenia-canary](https://github.com/xenia-canary/xenia-canary) · [extract-xiso](https://github.com/XboxDev/extract-xiso) · [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) · [Chakra Petch](https://fonts.google.com/specimen/Chakra+Petch) (the launcher's font, SIL OFL 1.1)

## License

MIT, see [LICENSE](LICENSE). It covers this project's own code only, not the game or its assets.
