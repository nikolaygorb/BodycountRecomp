#pragma once

#include <string>
#include <string_view>

namespace bodycount::menu::xml
{
  // The front end and the pause menu draw the same shapes from different textures.
  struct Style
  {
    std::string_view texture;
    std::string_view template_suffix;
    std::string_view unselected_bar; // the template of a list's bar when not highlighted
    int depth;
  };
  inline constexpr Style kFrontEnd{"frontend.main_menu", "", "unselectListBar", 0};
  inline constexpr Style kPause{"hud.effects", "IG", "unslctLstBarIG", -1500};

  constexpr int kButtonLeft = 284;
  constexpr int kButtonStep = 46;
  constexpr int kListStep = 66; // of buttons with a value

  // A menu button.
  std::string Button(const Style &style, std::string_view name, std::string_view label, int top);
  // One with the bar of the game's lists below it: "valueBar" holds the text "value" and either
  // "arrowBar", for a value to step through, or "plainBar".
  std::string ListButton(const Style &style, std::string_view name, int top);

  // Inserts `piece` before the first `next` that follows `after`; false when they aren't there.
  bool InsertBefore(std::string &text, std::string_view after, std::string_view next,
                    std::string_view piece);
} // namespace bodycount::menu::xml
