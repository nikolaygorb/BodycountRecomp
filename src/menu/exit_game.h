#pragma once

#include <cstdint>
#include <string>

#include <rex/hook.h>

namespace rex::ui
{
  class Window;
}

namespace bodycount::menu
{
  // The window EXIT GAME closes: once it exists / null before it goes.
  void SetExitWindow(rex::ui::Window *window);

  // Asks when the selected element is the entry (select_hook.cpp).
  void SelectExit(const PPCContext &ctx, uint8_t *base, uint32_t element);

  // The entry in the main menu's layout and in its screen (xml/file_hook.cpp).
  bool AddExitButton(std::string &layout);
  bool AddExitElement(std::string &menus);
} // namespace bodycount::menu
