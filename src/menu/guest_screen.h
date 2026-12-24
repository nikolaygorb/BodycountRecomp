#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../guest_memory.h"

namespace bodycount::menu
{
  // The game's names: 16 characters, compared as a whole.
  struct GuestId
  {
    template <size_t N>
      requires(N <= 16)
    consteval GuestId(const char (&name)[N])
    {
      std::copy_n(name, N, text);
    }
    char text[16] = {};
  };

  // A screen: a map of elements, walked as a list.
  constexpr uint32_t kScreenId = 8;
  constexpr uint32_t kScreenNavigation = 248;
  constexpr uint32_t kNavigationCircular = 2;
  constexpr uint32_t kScreenElementsEnd = 284;
  constexpr uint32_t kScreenFirstElement = 288;
  constexpr uint32_t kScreenCurrent = 336;
  constexpr uint32_t kScreenHasCurrent = 340;
  constexpr uint32_t kEntryNext = 4;
  constexpr uint32_t kEntryElement = 24;

  constexpr uint32_t kElementNode = 24;
  constexpr uint32_t kElementText = 28;
  constexpr uint32_t kElementId = 32;
  constexpr uint32_t kElementVisible = 166;
  constexpr uint32_t kElementEnabled = 167;

  inline bool HasId(const uint8_t *base, uint32_t address, const GuestId &id)
  {
    return std::memcmp(base + address, id.text, sizeof(id.text)) == 0;
  }

  // The highlighted element, 0 if there is none.
  inline uint32_t CurrentElement(const uint8_t *base, uint32_t screen)
  {
    using guest::LoadU32;
    return base[screen + kScreenHasCurrent]
               ? LoadU32(base, LoadU32(base, screen + kScreenCurrent) + kEntryElement)
               : 0;
  }
} // namespace bodycount::menu
