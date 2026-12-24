#pragma once

#include <string>
#include <string_view>

namespace bodycount::settings::ego
{
  std::string Ascii(std::string_view text);
  std::string Upper(std::string text);
  // At most `limit` characters.
  std::string Shorten(std::string text, size_t limit);
  // Whole sentences up to `limit` characters (the launcher shows the rest).
  std::string FirstSentences(std::string text, size_t limit);
} // namespace bodycount::settings::ego
