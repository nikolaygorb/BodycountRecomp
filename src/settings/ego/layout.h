#pragma once

#include <iterator>
#include <string>

#include "../../menu/guest_screen.h"

namespace bodycount::settings::ego
{

  constexpr menu::GuestId kFrontEndScreen = "pcSettings";
  constexpr menu::GuestId kPauseScreen = "pausePcSettings";

  // Ids of the elements, the same in both screens; the rows are the slots.
  constexpr menu::GuestId kTitleId = "pcTitle";
  constexpr menu::GuestId kHelpId = "pcHelp";
  inline constexpr menu::GuestId kSlotIds[] = {"pcRow0", "pcRow1", "pcRow2", "pcRow3",
                                               "pcRow4"};
  constexpr int kSlots = std::size(kSlotIds);

  // For menu/xml/file_hook.cpp; false when the text isn't the expected one.
  bool AddFrontEndLayout(std::string &layout);
  bool AddFrontEndScreen(std::string &menus);
  bool AddPauseLayout(std::string &layout);
  bool AddPauseScreen(std::string &menus);
} // namespace bodycount::settings::ego
