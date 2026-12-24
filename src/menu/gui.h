#pragma once

#include <cstdint>
#include <string>

#include <rex/hook.h>

#include "guest_screen.h"

namespace bodycount::menu
{
  constexpr uint32_t kNodeTop = 148;   // below its parent, in parts of the screen
  constexpr uint32_t kNodeAlpha = 284; // of the node and all below it, 0..1
  constexpr uint32_t kNodeFlags = 580; // 16 bits
  constexpr uint32_t kNodeVisible = 1u << 16;
  constexpr uint32_t kNodeName = 792;
  constexpr uint32_t kNodeFirstChild = 828;
  constexpr uint32_t kNodeChildrenEnd = 832;

  // The node `name` below `node`, 0 if there is none.
  uint32_t FindNode(const uint8_t *base, uint32_t node, const GuestId &name);
  void SetNodeText(const PPCContext &ctx, uint8_t *base, uint32_t node, const std::string &text);
  // With all nodes below it. Not for a node with animations, they set its alpha.
  void ShowNode(uint8_t *base, uint32_t node, bool shown);
  void PlayMenuSound(const PPCContext &ctx, uint8_t *base, const GuestId &sound);
} // namespace bodycount::menu
