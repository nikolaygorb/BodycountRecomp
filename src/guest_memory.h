// guest_memory.h - Big-endian guest memory access for the hooks
#pragma once

#include <bit>
#include <cstdint>

#include <rex/memory/utils.h>

namespace bodycount::guest
{
  inline uint32_t LoadU32(const uint8_t *base, uint32_t address)
  {
    return rex::memory::load_and_swap<uint32_t>(base + address);
  }

  inline void StoreU32(uint8_t *base, uint32_t address, uint32_t value)
  {
    rex::memory::store_and_swap<uint32_t>(base + address, value);
  }

  inline float LoadF32(const uint8_t *base, uint32_t address)
  {
    return std::bit_cast<float>(LoadU32(base, address));
  }

  inline void StoreF32(uint8_t *base, uint32_t address, float value)
  {
    StoreU32(base, address, std::bit_cast<uint32_t>(value));
  }

  inline double LoadF64(const uint8_t *base, uint32_t address)
  {
    return std::bit_cast<double>(rex::memory::load_and_swap<uint64_t>(base + address));
  }

  inline void StoreF64(uint8_t *base, uint32_t address, double value)
  {
    rex::memory::store_and_swap<uint64_t>(base + address, std::bit_cast<uint64_t>(value));
  }
} // namespace bodycount::guest
