#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "capabilities.h"
#include "launcher/launcher_settings.h"

namespace bodycount::settings
{
  // The page of the pad's key bindings.
  inline constexpr std::string_view kBindingsPage = "Bindings";

  // The rows with their choices for this machine.
  std::vector<rex::launcher::Row> LoadCatalog(const Capabilities &caps, std::string &error);
} // namespace bodycount::settings
