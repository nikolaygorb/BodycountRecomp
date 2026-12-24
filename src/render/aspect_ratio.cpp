#include "aspect_ratio.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string_view>

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ui/display_aspect.h>

#include "../guest_memory.h"

REX_EXTERN(__imp__sub_826DBC28);
REX_EXTERN(__imp__sub_826E0180);
REX_EXTERN(__imp__sub_826E6410);
REX_EXTERN(__imp__sub_824B6C18);
REX_EXTERN(__imp__sub_82D0D5E0);
REX_EXTERN(__imp__sub_82D0D838);
REX_EXTERN(__imp__sub_82D1F6C8);
REX_EXTERN(__imp__sub_82D1FAB0);
REX_EXTERN(__imp__sub_82D29218);

namespace
{
  namespace guest = bodycount::guest;
  namespace display = rex::ui::display_aspect;

  constexpr display::Ratio kDesign{16, 9};
  constexpr display::Ratio kWidest{32, 9};

  // The camera.
  constexpr uint32_t kCameraAspect = 784;      // float4, one value in all four
  constexpr uint32_t kCameraPerspective = 1012; // u8
  // Rows made with the projection that turn sizes on the screen from and to its shape.
  constexpr uint32_t kCameraPerAspect = 816; // float4, divided by the aspect
  constexpr uint32_t kCameraByAspect = 880;  // float4, times the aspect
  // Of the projection.
  constexpr uint32_t kCameraScaleX = 480;
  constexpr uint32_t kCameraScaleY = 500;

  constexpr float kTolerance = 1e-3f;

  // The GUI's vertices start with their place in clip space. A sprite is four of them, a text
  // counts its own.
  constexpr uint32_t kVertices = 16;
  constexpr uint32_t kSpriteVertexSize = 32;
  constexpr uint32_t kSpriteVertexCount = 4;
  constexpr uint32_t kTextVertexSize = 48;
  constexpr uint32_t kTextVertexCount = 784;

  // A sprite's node.
  constexpr uint32_t kNodeTransform = 304;
  constexpr uint32_t kNodeParent = 584; // the transform of the parent's node, null at the top
  constexpr uint32_t kNodeName = 792;

  // The nodes that lie over the world and have to cover all of it, by the start of their name: the
  // red edges of damage and death, blood and dirt on the screen, what darkens the game behind the
  // pause menu and behind messages.
  constexpr std::string_view kCovers[] = {
      "Punch",         "bloodBG",        "DeathVin",       "BloodSplat",     "MudSplat",
      "WaterSplat",    "ShrapnelSplat",  "FULLBG",         "popUpSafeFrame", "Pause_Darkness",
      "gradient",      "lowerRightMask", "tintBackground",
  };

  std::atomic<float> g_design_share{1.0f};
  uint32_t g_generation = 0;

  // Follows display_aspect.
  void Update()
  {
    if (display::GetGeneration() == g_generation)
    {
      return;
    }
    const display::Request request = display::GetRequest();
    g_generation = request.generation;
    const display::Ratio ratio = display::Clamp(request.ratio, kDesign, kWidest);
    const float share = ratio.valid() ? float(kDesign.value() / ratio.value()) : 1.0f;
    display::SetTitleFrameAspect(ratio);
    if (g_design_share.exchange(share, std::memory_order_relaxed) != share)
    {
      REXLOG_INFO("Aspect ratio: the cameras draw for {:.4f}, HUD and menus for 16:9",
                  kDesign.value() / double(share));
    }
  }

  void ScaleFloat4(uint8_t *base, uint32_t address, float scale)
  {
    for (uint32_t lane = address; lane < address + 16; lane += 4)
    {
      guest::StoreF32(base, lane, guest::LoadF32(base, lane) * scale);
    }
  }

  // Shadow and light cameras are square.
  bool DrawsForScreen(const uint8_t *base, uint32_t camera)
  {
    return base[camera + kCameraPerspective] &&
           guest::LoadF32(base, camera + kCameraAspect) > float(kDesign.value()) - kTolerance;
  }

  // Makes the projection for the frame's shape. The rest stays 16:9: the GUI turns its sprites and
  // places its markers in the world by it.
  void Project(PPCContext &ctx, uint8_t *base)
  {
    const uint32_t camera = ctx.r3.u32;
    const float share = bodycount::aspect::DesignShare();
    if (share == 1.0f || !DrawsForScreen(base, camera))
    {
      __imp__sub_826E0180(ctx, base);
      return;
    }
    ScaleFloat4(base, camera + kCameraAspect, 1.0f / share);
    __imp__sub_826E0180(ctx, base);
    ScaleFloat4(base, camera + kCameraAspect, share);
    ScaleFloat4(base, camera + kCameraByAspect, share);
    ScaleFloat4(base, camera + kCameraPerAspect, 1.0f / share);
  }

  // display_aspect has changed since the camera's projection was made.
  bool OutOfDate(const uint8_t *base, uint32_t camera)
  {
    const float drawn = guest::LoadF32(base, camera + kCameraScaleY) /
                        guest::LoadF32(base, camera + kCameraScaleX);
    const float aspect = guest::LoadF32(base, camera + kCameraAspect);
    return DrawsForScreen(base, camera) &&
           std::abs(drawn * bodycount::aspect::DesignShare() - aspect) > kTolerance;
  }

  // The parts of a cover cover too: bloodBG is four quarters of the screen.
  bool CoversScreen(const uint8_t *base, uint32_t node)
  {
    const char *name = reinterpret_cast<const char *>(base + node + kNodeName);
    if (std::ranges::any_of(kCovers, [name](std::string_view cover)
                            { return std::string_view(name, cover.size()) == cover; }))
    {
      return true;
    }
    const uint32_t parent = guest::LoadU32(base, node + kNodeParent);
    return parent != 0 && CoversScreen(base, parent - kNodeTransform);
  }

  // The 2D is made for 16:9 and keeps its shape.
  void Narrow(uint8_t *base, uint32_t vertices, uint32_t size, uint32_t count)
  {
    const float share = bodycount::aspect::DesignShare();
    if (share == 1.0f)
    {
      return;
    }
    for (uint32_t i = 0; i < count; ++i)
    {
      const uint32_t x = vertices + kVertices + i * size;
      guest::StoreF32(base, x, guest::LoadF32(base, x) * share);
    }
  }

  void NarrowSprite(uint8_t *base, uint32_t sprite)
  {
    Narrow(base, sprite, kSpriteVertexSize, kSpriteVertexCount);
  }

  void NarrowText(uint8_t *base, uint32_t text)
  {
    Narrow(base, text, kTextVertexSize, guest::LoadU32(base, text + kTextVertexCount));
  }
} // namespace

namespace bodycount::aspect
{
  float DesignShare() { return g_design_share.load(std::memory_order_relaxed); }
} // namespace bodycount::aspect

// Ends a frame in the main loop.
REX_HOOK_RAW(sub_824B6C18)
{
  Update();
  __imp__sub_824B6C18(ctx, base);
}

// Makes a camera's (r3) projection.
REX_HOOK_RAW(sub_826E0180)
{
  Project(ctx, base);
}

// Sets a camera's (r3) field of view, once a frame. The projection is only made again when that
// has changed.
REX_HOOK_RAW(sub_826E6410)
{
  if (OutOfDate(base, ctx.r3.u32))
  {
    PPCContext call = ctx;
    Project(call, base);
  }
  __imp__sub_826E6410(ctx, base);
}

// Draws a movie from f1 to f2 across the screen: the intro, menu backgrounds, briefings, loading.
REX_HOOK_RAW(sub_826DBC28)
{
  const double share = bodycount::aspect::DesignShare();
  ctx.f1.f64 *= share;
  ctx.f2.f64 *= share;
  __imp__sub_826DBC28(ctx, base);
}

// Makes the sprite (r3) of a node (r4).
REX_HOOK_RAW(sub_82D1FAB0)
{
  const uint32_t sprite = ctx.r3.u32;
  const uint32_t node = ctx.r4.u32;
  __imp__sub_82D1FAB0(ctx, base);
  if (!CoversScreen(base, node))
  {
    NarrowSprite(base, sprite);
  }
}

// The sprite (r3) behind a text.
REX_HOOK_RAW(sub_82D29218)
{
  const uint32_t sprite = ctx.r3.u32;
  __imp__sub_82D29218(ctx, base);
  NarrowSprite(base, sprite);
}

// The sprite (r3) of a button in a text.
REX_HOOK_RAW(sub_82D1F6C8)
{
  const uint32_t sprite = ctx.r3.u32;
  __imp__sub_82D1F6C8(ctx, base);
  NarrowSprite(base, sprite);
}

// The letters of a text and what lies under them; into an empty buffer (r3).
REX_HOOK_RAW(sub_82D0D838)
{
  const uint32_t text = ctx.r3.u32;
  __imp__sub_82D0D838(ctx, base);
  NarrowText(base, text);
}

REX_HOOK_RAW(sub_82D0D5E0)
{
  const uint32_t text = ctx.r3.u32;
  __imp__sub_82D0D5E0(ctx, base);
  NarrowText(base, text);
}
