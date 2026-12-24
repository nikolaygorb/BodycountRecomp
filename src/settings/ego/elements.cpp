#include "elements.h"

namespace bodycount::settings::ego
{
  using guest::LoadU32;

  uint32_t FindEntry(const ScreenCall &call, const menu::GuestId &id)
  {
    const uint32_t end = call.address + menu::kScreenElementsEnd;
    for (uint32_t entry = LoadU32(call.base, call.address + menu::kScreenFirstElement);
         entry != end; entry = LoadU32(call.base, entry + menu::kEntryNext))
    {
      if (menu::HasId(call.base, LoadU32(call.base, entry + menu::kEntryElement) + menu::kElementId,
                      id))
        return entry;
    }
    return 0;
  }

  uint32_t FindElement(const ScreenCall &call, const menu::GuestId &id)
  {
    const uint32_t entry = FindEntry(call, id);
    return entry ? LoadU32(call.base, entry + menu::kEntryElement) : 0;
  }
} // namespace bodycount::settings::ego
