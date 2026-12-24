#include "session.h"

#include <algorithm>

#include <rex/cvar.h>

#include "../utils.h"
#include "catalog.h"
#include "launcher/launcher_bindings.h"

namespace bodycount::settings
{
  using rex::launcher::Condition;

  bool Session::Open()
  {
    entries_.clear();
    status_.clear();
    const std::vector<std::string> names = {"hardware", "mapping"};
    rex::launcher::Settings files;
    files.Load(utils::SettingsDir(), names, true);
    if (!files.Validate(names, status_))
      return false;
    for (auto &row : LoadCatalog(ProbeCapabilities(), status_))
    {
      const auto *flag = rex::cvar::GetFlagInfo(row.key);
      if (!flag)
        continue;
      auto running = rex::cvar::GetFlagByName(row.key);
      if (flag->type == rex::cvar::FlagType::String)
        running = rex::launcher::QuoteString(running);
      auto stored = files.Get(row.file, row.key).value_or(running);
      Entry entry{std::move(row), running, stored, stored};
      // Live settings show what the game uses (an F4 overlay edit included).
      if (!entry.Restart())
        entry.saved = entry.selected = std::move(running);
      // A value of the files that isn't one of the choices stays selectable.
      if (!entry.IsBinding() && entry.ChoiceIndex() == entry.row.choices.size())
        entry.row.choices.push_back({entry.selected, CvarValue(entry.selected), ""});
      entries_.push_back(std::move(entry));
    }
    return !entries_.empty();
  }

  bool Session::Dirty() const { return std::ranges::any_of(entries_, &Entry::Changed); }

  bool Session::PendingRestart() const { return std::ranges::any_of(entries_, &Entry::Pending); }

  bool Session::Matches(const Condition &condition) const
  {
    if (!condition.any.empty())
      return std::ranges::any_of(condition.any,
                                 [&](const Condition &item) { return Matches(item); });
    if (condition.key.empty())
      return true;
    const auto entry = std::ranges::find_if(entries_, [&](const Entry &item)
                                            { return item.row.key == condition.key; });
    const auto current = entry == entries_.end() ? rex::cvar::GetFlagByName(condition.key)
                                                 : CvarValue(entry->selected);
    return current == CvarValue(condition.value);
  }

  std::vector<size_t> Session::Page(std::string_view page) const
  {
    std::vector<size_t> indices;
    for (size_t index = 0; index < entries_.size(); ++index)
    {
      const auto &row = entries_[index].row;
      if (row.page == page && Matches(row.visible_if) &&
          !(row.hide_if.set() && Matches(row.hide_if)))
        indices.push_back(index);
    }
    return indices;
  }

  std::string_view Session::LockReason(const Entry &entry) const
  {
    if (entry.IsBinding())
      return {};
    if (entry.row.choices.size() < 2)
      return "No other choice on this PC.";
    if (!Matches(entry.row.enable_if) || (entry.row.lock_if.set() && Matches(entry.row.lock_if)))
      return "Locked by another setting.";
    return {};
  }

  std::string Session::Help(const Entry &entry) const
  {
    std::string status(LockReason(entry));
    if (status.empty() && entry.Pending())
      status = entry.Changed() ? "Takes effect after APPLY and a restart of the game."
                               : "Restart the game to use this.";
    else if (status.empty() && entry.Restart())
      status = "Takes effect after a restart of the game.";
    if (status.empty() || entry.row.help.empty())
      return status + entry.row.help;
    return status + " " + entry.row.help;
  }

  bool Session::Move(size_t index, int direction)
  {
    status_.clear();
    return entries_[index].Move(direction);
  }

  void Session::SetBinding(size_t index, std::string_view key, bool append)
  {
    Entry &entry = entries_[index];
    status_.clear();
    auto keys = append ? rex::launcher::bindings::KeyList(entry.selected)
                       : std::vector<std::string>{};
    if (!key.empty() && std::ranges::find(keys, key) == keys.end())
      keys.emplace_back(key);
    entry.selected = rex::launcher::bindings::KeyListValue(keys);
  }
} // namespace bodycount::settings
