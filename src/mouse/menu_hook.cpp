#include <cstdint>
#include <optional>

#include <rex/hook.h>

#include "../guest_memory.h"
#include "../menu/gui.h"
#include "../menu/guest_screen.h"
#include "../menu/navigation.h"
#include "menu_bounds.h"
#include "menu_pointer.h"
#include "pad_tap.h"

REX_EXTERN(__imp__sub_82D1BFB8);
REX_EXTERN(__imp__sub_82D701F0);
REX_EXTERN(__imp__sub_82D72078);

namespace
{
  using namespace bodycount::menu;
  using bodycount::mouse::ElementRect;
  using bodycount::mouse::NodeRect;
  using bodycount::mouse::PadButton;
  using bodycount::mouse::PointerAction;
  using bodycount::mouse::PointerEvent;
  using bodycount::mouse::Rect;
  using bodycount::guest::LoadU32;

  // Where the ids of the pad actions are kept.
  constexpr uint32_t kActionUp = 0x83283438;
  constexpr uint32_t kActionDown = 0x8328343C;
  constexpr uint32_t kActionLeft = 0x83283440;
  constexpr uint32_t kActionRight = 0x83283444;
  constexpr uint32_t kActionPrevious = 0x83283448;
  constexpr uint32_t kActionNext = 0x8328344C;
  constexpr uint32_t kActionSelect = 0x83283450;
  constexpr uint32_t kActionBack = 0x83283454;
  constexpr uint32_t kActionStart = 0x83283458;

  // How many notices are open.
  constexpr uint32_t kNoticeCount = 0x832D9400;

  constexpr GuestId kTitleScreenId = "startMenu";

  // An element that holds one of several values.
  constexpr uint32_t kListVtable = 0x821195EC;
  constexpr uint32_t kListLeftArrow = 472;
  constexpr uint32_t kListRightArrow = 476;

  // The menus run on one guest thread.
  uint32_t g_pressed = 0; // the action the mouse holds during this update

  // The map entry of the selectable element under the pointer, 0 if there is none. The smallest
  // one wins: the highlighted element is drawn larger and can reach over its neighbours.
  uint32_t EntryAt(const PPCContext &ctx, uint8_t *base, uint32_t screen, const PointerEvent &event)
  {
    uint32_t found = 0;
    float found_area = 0;
    for (uint32_t entry = LoadU32(base, screen + kScreenFirstElement);
         entry && entry != screen + kScreenElementsEnd; entry = LoadU32(base, entry + kEntryNext))
    {
      const uint32_t element = LoadU32(base, entry + kEntryElement);
      if (!base[element + kElementVisible] || !base[element + kElementEnabled])
        continue;
      const Rect rect = ElementRect(ctx, base, element);
      if (rect.Contains(event.x, event.y) && (!found || rect.Area() < found_area))
      {
        found = entry;
        found_area = rect.Area();
      }
    }
    return found;
  }

  // The action a click stands for: the arrows of a list and the left one of a PC SETTINGS row
  // (menu/xml/markup.h) change the value, anything else is selected.
  uint32_t ClickAction(const PPCContext &ctx, uint8_t *base, uint32_t entry,
                       const PointerEvent &event)
  {
    if (!entry)
      return 0;
    const uint32_t element = LoadU32(base, entry + kEntryElement);
    if (LoadU32(base, element) == kListVtable)
    {
      if (NodeRect(ctx, base, LoadU32(base, element + kListLeftArrow))
              .Contains(event.x, event.y))
        return kActionLeft;
      if (NodeRect(ctx, base, LoadU32(base, element + kListRightArrow))
              .Contains(event.x, event.y))
        return kActionRight;
    }
    else if (const uint32_t node = LoadU32(base, element + kElementNode))
    {
      const uint32_t bar = FindNode(base, node, "arrowBar"); // hidden as a whole
      if (NodeRect(ctx, base, bar).Contains(event.x, event.y) &&
          NodeRect(ctx, base, FindNode(base, bar, "arrowBarLeft")).Contains(event.x, event.y))
        return kActionLeft;
    }
    return kActionSelect;
  }

  uint32_t HandleEvent(const PPCContext &ctx, uint8_t *base, uint32_t screen,
                       const PointerEvent &event)
  {
    switch (event.action)
    {
    case PointerAction::kMove:
    case PointerAction::kClick:
    {
      const uint32_t entry = EntryAt(ctx, base, screen, event);
      // A circular screen turns its elements around, one step per move: only the wheel turns it.
      if (entry && LoadU32(base, screen + kScreenNavigation) != kNavigationCircular)
        MoveTo(ctx, base, screen, entry);
      return event.action == PointerAction::kClick ? ClickAction(ctx, base, entry, event) : 0;
    }
    case PointerAction::kBack:
      return kActionBack;
    case PointerAction::kStart:
      return kActionStart;
    case PointerAction::kUp:
      return kActionUp;
    case PointerAction::kDown:
      return kActionDown;
    case PointerAction::kLeft:
      return kActionLeft;
    case PointerAction::kRight:
      return kActionRight;
    case PointerAction::kPrevious:
      return kActionPrevious;
    case PointerAction::kNext:
      return kActionNext;
    }
    return 0;
  }
} // namespace

// The menu manager's update. With a notice open it may leave out its top screen.
REX_HOOK_RAW(sub_82D72078)
{
  if (LoadU32(base, kNoticeCount))
  {
    if (const auto event = bodycount::mouse::NextMenuPointerEvent(kNoticeCount))
    {
      if (event->action == PointerAction::kClick)
        bodycount::mouse::TapPadButton(PadButton::kA);
      else if (event->action == PointerAction::kBack)
        bodycount::mouse::TapPadButton(PadButton::kB);
    }
  }
  __imp__sub_82D72078(ctx, base);
}

// r3 = the menu manager's top screen.
REX_HOOK_RAW(sub_82D701F0)
{
  const uint32_t screen = ctx.r3.u32;
  if (!LoadU32(base, kNoticeCount))
  {
    if (const auto event = bodycount::mouse::NextMenuPointerEvent(screen))
    {
      if (event->action == PointerAction::kClick && HasId(base, screen + kScreenId, kTitleScreenId))
        bodycount::mouse::TapPadButton(PadButton::kStart);
      else
        g_pressed = HandleEvent(ctx, base, screen, *event);
    }
  }
  __imp__sub_82D701F0(ctx, base);
  g_pressed = 0;
}

// Was the action (r4) pressed in this frame?
REX_HOOK_RAW(sub_82D1BFB8)
{
  if (g_pressed && ctx.r4.u32 == LoadU32(base, g_pressed))
  {
    ctx.r3.u64 = 1;
    return;
  }
  __imp__sub_82D1BFB8(ctx, base);
}
