#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <rex/hook.h>

#include "../../menu/guest_screen.h"
#include "../pages.h"

namespace bodycount::settings::ego
{
  // A call of the game for the screen at `address`.
  struct ScreenCall
  {
    const PPCContext &ctx;
    uint8_t *base;
    uint32_t address;
  };

  class Screen
  {
  public:
    void Open();
    // False when the game is to leave the screen.
    bool Back(const ScreenCall &call);
    void Select(const ScreenCall &call);
    void Move(const ScreenCall &call, int rows);
    void Change(const ScreenCall &call, int direction);
    void Draw(const ScreenCall &call);

  private:
    // The row that is highlighted.
    size_t Cursor(const ScreenCall &call) const;
    void Place(const ScreenCall &call, size_t cursor);
    void DrawRows(const ScreenCall &call);
    void SetText(const ScreenCall &call, const menu::GuestId &element, const menu::GuestId &node,
                 std::string text);

    Pages pages_;
    Page page_ = Page::kClosed; // the one that is drawn
    std::vector<MenuRow> rows_;
    size_t first_ = 0;               // the row in the first slot
    std::map<Page, size_t> cursors_; // where each page was left
    std::map<std::string, std::string> texts_; // what the nodes show
    bool changed_ = false;                     // the rows are to be drawn again
  };
} // namespace bodycount::settings::ego
