#include "entry.h"

#include <algorithm>

#include <rex/cvar.h>

#include "launcher/launcher_bindings.h"

namespace bodycount::settings
{
  using rex::launcher::RowKind;
  using rex::launcher::SameValue;

  std::string CvarValue(std::string_view value)
  {
    if (!value.empty() && value.front() == '"')
    {
      try
      {
        return toml::parse("value = " + std::string(value))["value"].value_or(std::string(value));
      }
      catch (const toml::parse_error &)
      {
      }
    }
    return std::string(value);
  }

  bool Entry::Restart() const
  {
    const auto *flag = rex::cvar::GetFlagInfo(row.key);
    // The SDK reads binding strings on input threads without the cvar lock.
    return row.restart || IsBinding() ||
           (flag && flag->lifecycle != rex::cvar::Lifecycle::kHotReload);
  }

  bool Entry::Changed() const { return !SameValue(saved, selected); }

  bool Entry::Pending() const { return Restart() && !SameValue(selected, running); }

  size_t Entry::ChoiceIndex() const
  {
    const auto found = std::ranges::find_if(row.choices, [&](const auto &choice)
                                            { return SameValue(choice.value, selected); });
    return size_t(found - row.choices.begin());
  }

  bool Entry::Move(int direction)
  {
    const size_t count = row.choices.size();
    if (count < 2)
      return false;
    const size_t current = std::min(ChoiceIndex(), count - 1);
    size_t next;
    if (row.kind == RowKind::kSlider)
      next = direction < 0 ? (current ? current - 1 : 0) : std::min(current + 1, count - 1);
    else
      next = (current + (direction < 0 ? count - 1 : 1)) % count;
    if (next == current)
      return false;
    selected = row.choices[next].value;
    return true;
  }

  std::string Entry::ValueLabel() const
  {
    if (IsBinding())
    {
      std::string text;
      for (const auto &key : rex::launcher::bindings::KeyList(selected))
        text += (text.empty() ? "" : ", ") + rex::launcher::bindings::PrettyKey(key);
      return text.empty() ? "Unbound" : text;
    }
    const size_t index = ChoiceIndex();
    return index < row.choices.size() ? row.choices[index].label : CvarValue(selected);
  }
} // namespace bodycount::settings
