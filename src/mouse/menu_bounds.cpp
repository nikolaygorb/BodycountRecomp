#include "menu_bounds.h"

#include "../guest_memory.h"
#include "../menu/gui.h"

REX_EXTERN(__imp__sub_821FE340);
REX_EXTERN(__imp__sub_821FEA90);

namespace bodycount::mouse
{
  using namespace menu;
  using guest::LoadF32;
  using guest::LoadU32;

  namespace
  {
    constexpr uint32_t kNodeDrawnTransform = 304;
    constexpr uint32_t kTextTransform = 192;
    constexpr int kMaxNodeDepth = 8;

    // In parts of the screen.
    constexpr float kFullSize = 0.99f;
    constexpr float kLineSize = 0.005f;

    bool IsShown(const uint8_t *base, uint32_t node)
    {
      return LoadU32(base, node + kNodeFlags) & kNodeVisible && LoadF32(base, node + kNodeAlpha) > 0;
    }

    struct NodeBounds
    {
      Rect pictures, texts;
    };

    // The quad of a transform; `corners` is the title's function that fills four vectors in clip
    // space.
    Rect QuadRect(const PPCContext &ctx, uint8_t *base, void (*corners)(PPCContext &, uint8_t *),
                  uint32_t transform)
    {
      constexpr uint32_t kFrame = 0x100, kQuad = 0x80;
      PPCContext call = ctx;
      call.r1.u64 = (ctx.r1.u32 - kFrame) & ~0xFu;
      const uint32_t quad = call.r1.u32 + kQuad;
      call.r3.u64 = quad;
      call.r4.u64 = transform;
      corners(call, base);
      Rect rect;
      for (uint32_t corner = quad; corner < quad + 64; corner += 16)
        rect.Add((LoadF32(base, corner) + 1) / 2, (1 - LoadF32(base, corner + 4)) / 2);
      return rect;
    }

    void AddNode(const PPCContext &ctx, uint8_t *base, uint32_t node, NodeBounds &bounds,
                 int depth = 0)
    {
      const Rect rect = QuadRect(ctx, base, __imp__sub_821FEA90, node + kNodeDrawnTransform);
      if (std::min(rect.Width(), rect.Height()) > kLineSize)
      {
        if (rect.Width() < kFullSize)
          bounds.pictures.Add(rect);
        else if (rect.Height() < kFullSize)
          bounds.texts.Add(rect);
      }
      if (depth == kMaxNodeDepth)
        return;
      const uint32_t end = LoadU32(base, node + kNodeChildrenEnd);
      for (uint32_t entry = LoadU32(base, node + kNodeFirstChild); entry < end; entry += 4)
      {
        const uint32_t child = LoadU32(base, entry);
        if (IsShown(base, child))
          AddNode(ctx, base, child, bounds, depth + 1);
      }
    }
  } // namespace

  Rect NodeRect(const PPCContext &ctx, uint8_t *base, uint32_t node)
  {
    NodeBounds bounds;
    if (node && IsShown(base, node))
      AddNode(ctx, base, node, bounds);
    return bounds.pictures.Width() > 0 ? bounds.pictures : bounds.texts;
  }

  Rect ElementRect(const PPCContext &ctx, uint8_t *base, uint32_t element)
  {
    if (const uint32_t text = LoadU32(base, element + kElementText))
      return QuadRect(ctx, base, __imp__sub_821FE340, text + kTextTransform);
    return NodeRect(ctx, base, LoadU32(base, element + kElementNode));
  }
} // namespace bodycount::mouse
