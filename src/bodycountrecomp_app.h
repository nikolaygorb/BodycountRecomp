// bodycountrecomp - ReXGlue Recompiled Project
//
// Customize your app by overriding virtual hooks from rex::ReXApp.

#pragma once

#include <memory>

#include <rex/cvar.h>
#include <rex/rex_app.h>
#include <rex/runtime.h>

#include "debug_tools.h"
#include "fov/fov.h"
#include "game_cvars.h"
#include "menu/exit_game.h"
#include "mouse/menu_pointer.h"
#include "mouse/mouse_look.h"
#include "render/graphics_backend.h"
#include "settings/input/capture.h"
#include "timing/frame_rate.h"
#include "utils.h"

#ifdef REXGLUE_ENABLE_PERF_COUNTERS
#include <rex/perf/counter.h>
#endif

class BodycountrecompApp : public rex::ReXApp
{
public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext &ctx)
  {
    return std::unique_ptr<BodycountrecompApp>(new BodycountrecompApp(ctx, "bodycountrecomp",
                                                                      PPCImageConfig));
  }

  void OnPreSetup(rex::RuntimeConfig &config) override
  {
    graphics_backend::LoadGpuPlugin(config);
    bodycount::timing::InitializeFrameRate();
  }

  void OnPostSetup() override
  {
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
    // SDK exposes the perf_log_csv cvar but never wires it up; do it here so
    // --perf_log_csv=<path> actually produces per-frame CSV output.
    // Use GetFlagByName to avoid needing a cross-DLL declaration of the cvar.
    rex::perf::SetCsvLogPath(rex::cvar::GetFlagByName("perf_log_csv"));
#endif

    // Run debug tools only if enabled via hardware.toml (dev_debug_runtime = true)
    if (REXCVAR_GET(dev_debug_runtime))
    {
      debug_tools::PerformMissingFunctionScan();
      debug_tools::PerformStubSweep();
    }
  }

  void OnCreateDialogs(rex::ui::ImGuiDrawer *drawer) override
  {
    bodycount::fov::Init(drawer);
    bodycount::mouse::MouseLook::Get().Attach(window(), drawer, [this]
                                              { return HasInteractiveOverlay(); });
    bodycount::mouse::AttachMenuPointer(window());
    bodycount::menu::SetExitWindow(window());
    bodycount::settings::input::Attach(window());
  }

  bool HasAppOverlay() const override
  {
    return bodycount::fov::IsOpen();
  }

  // ReXApp hard-exits after terminating the title; OnShutdown is not reached on that path.
  void OnPreTerminateTitle() override
  {
    DetachWindow();
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
    rex::perf::FlushCsv();
#endif
  }

  void OnShutdown() override
  {
    DetachWindow();
    bodycount::fov::Shutdown();
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
    rex::perf::FlushCsv();
#endif
  }

  void OnConfigurePaths(rex::PathConfig &paths) override
  {
    // --game_data_root / REX_GAME_DATA_ROOT still win: this cvar is read
    // before any config file loads, so it's already non-empty here if set.
    if (paths.game_data_root.empty())
    {
      paths.game_data_root = utils::RepoRoot() / "assets";
    }

    // Hardware/rendering settings become the SDK's primary config file, so
    // the in-game Settings overlay's "Save to config" also lands here.
    paths.config_path = utils::SettingsDir() / "hardware.toml";

    // Input mapping lives in its own file, loaded manually below (the SDK
    // only auto-loads the single path above).
    utils::LoadSettingsFiles();
  }

private:
  void DetachWindow()
  {
    bodycount::settings::input::Detach();
    bodycount::menu::SetExitWindow(nullptr);
    bodycount::mouse::DetachMenuPointer();
    bodycount::mouse::MouseLook::Get().Detach();
  }
};
