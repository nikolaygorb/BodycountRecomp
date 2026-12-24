#include <algorithm>

#include <fmt/format.h>

#include "../../menu/gui.h"
#include "../../menu/xml/markup.h"
#include "elements.h"
#include "layout.h"
#include "text.h"

namespace bodycount::settings::ego
{
  namespace
  {
    // What fits the button, the bar below it and the text beside the rows.
    constexpr size_t kLabelLength = 25;
    constexpr size_t kValueLength = 22;
    constexpr size_t kHelpLength = 200;

    void ShowElement(const ScreenCall &call, uint32_t element, bool shown)
    {
      call.base[element + menu::kElementVisible] = shown;
      menu::ShowNode(call.base, guest::LoadU32(call.base, element + menu::kElementNode), shown);
    }
  } // namespace

  void Screen::Draw(const ScreenCall &call)
  {
    changed_ |= pages_.Update();
    const Page page = pages_.Current();
    if (page == Page::kClosed)
      return; // the game is leaving the screen
    if (page != page_ || changed_)
    {
      const bool same_page = page == page_;
      const size_t cursor = same_page ? Cursor(call) : 0;
      rows_ = pages_.Rows();
      if (!same_page)
      {
        // A deeper page starts at its first row, a step back returns to where it was left.
        if (page > page_)
          cursors_.erase(page);
        page_ = page;
        first_ = 0;
      }
      Place(call, same_page ? cursor : cursors_[page]);
      DrawRows(call);
      changed_ = false;
    }
    SetText(call, kHelpId, "text",
            FirstSentences(Ascii(rows_[Cursor(call)].help), kHelpLength));
  }

  void Screen::DrawRows(const ScreenCall &call)
  {
    // Rows without values are as close together as the game's own buttons.
    const bool values = std::ranges::any_of(rows_, [](const MenuRow &row)
                                            { return !row.value.empty(); });
    const float step = float(values ? menu::xml::kListStep : menu::xml::kButtonStep) / 720;
    float top = 0;
    for (size_t slot = 0; slot < kSlots; ++slot)
    {
      const uint32_t element = FindElement(call, kSlotIds[slot]);
      if (!element)
        continue;
      const size_t index = first_ + slot;
      const bool shown = index < rows_.size();
      ShowElement(call, element, shown);
      const uint32_t node = guest::LoadU32(call.base, element + menu::kElementNode);
      if (slot == 0)
        top = guest::LoadF32(call.base, node + menu::kNodeTop);
      guest::StoreF32(call.base, node + menu::kNodeTop, top + float(slot) * step);
      if (!shown)
        continue;
      const MenuRow &row = rows_[index];
      menu::ShowNode(call.base, menu::FindNode(call.base, node, "valueBar"), !row.value.empty());
      const bool steps = row.command == Command::kChange;
      menu::ShowNode(call.base, menu::FindNode(call.base, node, "arrowBar"), steps);
      menu::ShowNode(call.base, menu::FindNode(call.base, node, "plainBar"), !steps);
      const char *colon = row.value.empty() ? "" : ":";
      SetText(call, kSlotIds[slot], "label", Shorten(Upper(Ascii(row.label)), kLabelLength) + colon);
      SetText(call, kSlotIds[slot], "value", Shorten(Upper(Ascii(row.value)), kValueLength));
    }
    std::string title = pages_.Title();
    if (rows_.size() > kSlots)
      title += fmt::format(" {}-{}/{}", first_ + 1, first_ + kSlots, rows_.size());
    SetText(call, kTitleId, "title", Upper(Ascii(title)));
  }

  void Screen::SetText(const ScreenCall &call, const menu::GuestId &element,
                       const menu::GuestId &node, std::string text)
  {
    const auto [shown, first_time] = texts_.try_emplace(fmt::format("{}/{}", element.text, node.text));
    if (!first_time && shown->second == text)
      return;
    if (const uint32_t address = FindElement(call, element))
    {
      const uint32_t parent = guest::LoadU32(call.base, address + menu::kElementNode);
      if (const uint32_t found = menu::FindNode(call.base, parent, node))
        menu::SetNodeText(call.ctx, call.base, found, text);
    }
    shown->second = std::move(text);
  }
} // namespace bodycount::settings::ego
