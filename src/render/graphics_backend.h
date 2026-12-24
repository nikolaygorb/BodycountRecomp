#pragma once

#include <rex/runtime.h>

namespace graphics_backend
{
  // Loads the plugin with the graphics_backend asked for. With "any", or when that fails, the SDK
  // loads it itself afterwards.
  void LoadGpuPlugin(rex::RuntimeConfig &config);
} // namespace graphics_backend
