#include "graphics_backend.h"

#include <string>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/gpu_plugin.h>

REXCVAR_DEFINE_STRING(graphics_backend, "any", "GPU",
                      "Graphics API backend: any, d3d11, d3d12, vulkan")
    .allowed({"any", "d3d11", "d3d12", "vulkan"});

namespace graphics_backend
{
  void LoadGpuPlugin(rex::RuntimeConfig &config)
  {
    const std::string backend = REXCVAR_GET(graphics_backend);
    if (backend == "any" || config.gpu_plugin.empty())
      return;

    config.graphics = rex::system::LoadGpuPlugin(config.gpu_plugin, backend);
    if (!config.graphics)
      REXLOG_WARN("graphics_backend '{}' unavailable, falling back to automatic selection",
                  backend);
  }
} // namespace graphics_backend
