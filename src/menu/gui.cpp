#include "gui.h"

#include <algorithm>
#include <cstring>

REX_EXTERN(sub_82B6C0D0);
REX_EXTERN(sub_82D739B8);

namespace bodycount::menu
{
  using guest::LoadU32;
  using guest::StoreU32;

  namespace
  {
    constexpr uint32_t kGui = 0x8327AB9C; // the GUI manager
    constexpr uint32_t kGuiSounds = 32;

    // For a call from a hook, with `frame` bytes of guest stack.
    PPCContext CallContext(const PPCContext &ctx, uint32_t frame)
    {
      PPCContext call = ctx;
      call.r1.u64 = (ctx.r1.u32 - frame) & ~0xFu;
      return call;
    }
  } // namespace

  uint32_t FindNode(const uint8_t *base, uint32_t node, const GuestId &name)
  {
    const uint32_t end = LoadU32(base, node + kNodeChildrenEnd);
    for (uint32_t entry = LoadU32(base, node + kNodeFirstChild); entry < end; entry += 4)
    {
      const uint32_t child = LoadU32(base, entry);
      if (HasId(base, child + kNodeName, name))
        return child;
      if (const uint32_t found = FindNode(base, child, name))
        return found;
    }
    return 0;
  }

  // sub_82D739B8 takes the game's string object, which has the address of the characters at +8. A
  // text that is no tag of the language file is drawn as it is.
  void SetNodeText(const PPCContext &ctx, uint8_t *base, uint32_t node, const std::string &text)
  {
    constexpr uint32_t kFrame = 0x300, kString = 0x80, kCharacters = 0x90;
    PPCContext call = CallContext(ctx, kFrame);
    const uint32_t string = call.r1.u32 + kString;
    const uint32_t characters = call.r1.u32 + kCharacters;
    const size_t size = std::min<size_t>(text.size(), kFrame - kCharacters - 1);
    std::memcpy(base + characters, text.data(), size);
    base[characters + size] = 0;
    StoreU32(base, string + 8, characters);
    call.r3.u64 = node;
    call.r4.u64 = string;
    sub_82D739B8(call, base);
  }

  void ShowNode(uint8_t *base, uint32_t node, bool shown)
  {
    guest::StoreF32(base, node + kNodeAlpha, shown ? 1.0f : 0.0f);
  }

  void PlayMenuSound(const PPCContext &ctx, uint8_t *base, const GuestId &sound)
  {
    constexpr uint32_t kId = 0x80;
    const uint32_t sounds = LoadU32(base, LoadU32(base, kGui) + kGuiSounds);
    if (!sounds)
      return;
    PPCContext call = CallContext(ctx, 0x100);
    std::memcpy(base + call.r1.u32 + kId, sound.text, sizeof(sound.text));
    call.r3.u64 = sounds;
    call.r4.u64 = call.r1.u32 + kId;
    sub_82B6C0D0(call, base);
  }
} // namespace bodycount::menu
