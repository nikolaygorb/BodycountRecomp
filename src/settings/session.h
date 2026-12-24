#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "entry.h"

namespace bodycount::settings
{
  class Session
  {
  public:
    bool Open();
    bool Apply(); // persistence.cpp
    bool Dirty() const;
    bool PendingRestart() const;

    // The entries a page shows now, as indices.
    std::vector<size_t> Page(std::string_view page) const;
    const Entry &At(size_t index) const { return entries_[index]; }
    // Why an entry can't be changed now, empty if it can.
    std::string_view LockReason(const Entry &entry) const;
    std::string Help(const Entry &entry) const;

    bool Move(size_t index, int direction);
    // key empty: clear.
    void SetBinding(size_t index, std::string_view key, bool append);

    // The result of the last action, or why the settings can't be used.
    const std::string &Status() const { return status_; }

  private:
    bool Matches(const rex::launcher::Condition &condition) const;

    std::vector<Entry> entries_;
    std::string status_;
  };
} // namespace bodycount::settings
