#pragma once

#include <string>
#include <string_view>

#include "launcher/launcher_settings.h"

namespace bodycount::settings
{
  // A settings file value as the cvar takes it: "\"fsr3\"" -> fsr3.
  std::string CvarValue(std::string_view value);

  struct Entry
  {
    rex::launcher::Row row;
    rex::launcher::ValueText running;  // what the game uses now
    rex::launcher::ValueText saved;    // what the settings file holds
    rex::launcher::ValueText selected; // what the menu shows

    bool IsBinding() const { return row.kind == rex::launcher::RowKind::kKeybind; }
    bool Restart() const;       // takes effect after a restart
    bool Changed() const;       // not saved yet
    bool Pending() const;       // saved or selected, waiting for a restart
    size_t ChoiceIndex() const; // row.choices.size() when not one of them

    bool Move(int direction);
    std::string ValueLabel() const;
  };
} // namespace bodycount::settings
