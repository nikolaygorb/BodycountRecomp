#include "screen.h"

#include <algorithm>

#include "../../menu/gui.h"
#include "../../menu/navigation.h"
#include "elements.h"
#include "layout.h"

namespace bodycount::settings::ego
{
  void Screen::Open()
  {
    pages_.Open();
    page_ = Page::kClosed;
    cursors_.clear();
    texts_.clear();
  }

  size_t Screen::Cursor(const ScreenCall &call) const
  {
    if (const uint32_t current = menu::CurrentElement(call.base, call.address))
    {
      for (size_t slot = 0; slot < kSlots; ++slot)
      {
        if (menu::HasId(call.base, current + menu::kElementId, kSlotIds[slot]))
          return std::min(first_ + slot, rows_.size() - 1);
      }
    }
    return first_;
  }

  // Scrolls to the row and highlights it.
  void Screen::Place(const ScreenCall &call, size_t cursor)
  {
    cursor = std::min(cursor, rows_.size() - 1);
    const size_t last_first = rows_.size() - std::min<size_t>(rows_.size(), kSlots);
    const size_t lowest = cursor < kSlots ? 0 : cursor - kSlots + 1;
    const size_t first = std::min(std::clamp(first_, lowest, cursor), last_first);
    changed_ |= first != first_;
    first_ = first;
    if (const uint32_t entry = FindEntry(call, kSlotIds[cursor - first_]))
      menu::MoveTo(call.ctx, call.base, call.address, entry);
  }

  void Screen::Move(const ScreenCall &call, int rows)
  {
    if (rows_.empty())
      return;
    const auto count = int(rows_.size());
    Place(call, size_t((int(Cursor(call)) + rows + count) % count));
  }

  void Screen::Change(const ScreenCall &call, int direction)
  {
    if (rows_.empty() || !pages_.Change(rows_[Cursor(call)], direction))
      return;
    menu::PlayMenuSound(call.ctx, call.base, "LIChange");
    changed_ = true;
  }

  void Screen::Select(const ScreenCall &call)
  {
    if (rows_.empty())
      return;
    const size_t cursor = Cursor(call);
    cursors_[page_] = cursor;
    // The result of APPLY is the help text of its own row, the last section.
    if (rows_[cursor].command == Command::kApply)
      cursors_[Page::kSections] = SIZE_MAX;
    pages_.Select(rows_[cursor]);
    changed_ = true;
  }

  bool Screen::Back(const ScreenCall &call)
  {
    if (!pages_.Back())
      return false;
    menu::PlayMenuSound(call.ctx, call.base, "Back");
    changed_ = true;
    return true;
  }
} // namespace bodycount::settings::ego
