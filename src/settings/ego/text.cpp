#include "text.h"

#include <algorithm>
#include <utility>

namespace bodycount::settings::ego
{
  std::string Ascii(std::string_view text)
  {
    static constexpr std::pair<std::string_view, std::string_view> kReplace[] = {
        {"\xC3\x97", "x"},     {"\xC2\xB0", " deg"},  {"\xC2\xB5", "u"},     {"\xC2\xB7", "-"},
        {"\xE2\x80\x93", "-"}, {"\xE2\x80\x94", "-"}, {"\xE2\x80\x99", "'"}, {"\xE2\x80\xA6", "..."}};
    std::string result;
    while (!text.empty())
    {
      const auto found = std::ranges::find_if(kReplace, [&](const auto &pair)
                                              { return text.starts_with(pair.first); });
      if (found != std::end(kReplace))
      {
        result += found->second;
        text.remove_prefix(found->first.size());
        continue;
      }
      if (static_cast<unsigned char>(text.front()) < 0x80)
        result += text.front();
      text.remove_prefix(1);
    }
    return result;
  }

  std::string Upper(std::string text)
  {
    for (char &c : text)
      c = c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c;
    return text;
  }

  std::string Shorten(std::string text, size_t limit)
  {
    if (text.size() > limit)
      text.replace(limit - 3, std::string::npos, "...");
    return text;
  }

  std::string FirstSentences(std::string text, size_t limit)
  {
    if (text.size() <= limit)
      return text;
    const size_t end = text.rfind(". ", limit);
    return end == std::string::npos ? Shorten(std::move(text), limit) : text.substr(0, end + 1);
  }
} // namespace bodycount::settings::ego
