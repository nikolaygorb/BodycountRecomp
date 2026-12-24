#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "launcher/launcher_settings.h"

namespace bodycount::settings
{
  struct Capabilities
  {
    bool fsr3 = false, fsr4 = false, fg3 = false, fg4 = false;
    bool xess = false, dlss = false, dlss_fg = false;
    std::vector<rex::launcher::Choice> resolutions;

    // A choice's `only` condition ("windows", "fsr4:upscaler", "file:<dll>", a|b).
    bool Allows(const std::string &condition) const;
    // An upscaler / frame generation provider ("fsr3", "xess", ...); "off" always.
    bool Supports(std::string_view provider, bool frame_generation) const;
  };

  Capabilities ProbeCapabilities();
} // namespace bodycount::settings
