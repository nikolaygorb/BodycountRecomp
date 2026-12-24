#pragma once

#include <cstdint>

namespace bodycount::platform
{
  // language: the console's number, the user_language cvar.
  bool IsShippedLanguage(uint32_t language);
} // namespace bodycount::platform
