#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "generated/default/bodycountrecomp_init.h"

#include <rex/hook.h>
#include <rex/logging.h>

#include "../../guest_memory.h"
#include "../../settings/ego/layout.h"
#include "../exit_game.h"

REX_EXTERN(__imp__sub_82C6CC68);

namespace
{
  using bodycount::guest::LoadU32;
  using bodycount::guest::StoreU32;

  // A file in memory. Its buffer belongs to the allocator it was loaded with.
  constexpr uint32_t kFileData = 4;
  constexpr uint32_t kFileSize = 8;
  constexpr uint32_t kAllocate = 8; // in the allocator's vtable
  constexpr uint32_t kFree = 16;

  struct Edit
  {
    std::string_view path; // the end of it
    bool (*add)(std::string &text);
  };
  constexpr Edit kEdits[] = {
      {"/front_end/main_menu.xml", bodycount::menu::AddExitButton},
      {"/front_end_menus.xml", bodycount::menu::AddExitElement},
      {"/front_end/options.xml", bodycount::settings::ego::AddFrontEndLayout},
      {"/front_end_menus.xml", bodycount::settings::ego::AddFrontEndScreen},
      {"/in_game/pause_options.xml", bodycount::settings::ego::AddPauseLayout},
      {"/in_game_menus.xml", bodycount::settings::ego::AddPauseScreen},
  };

  uint32_t CallAllocator(const PPCContext &context, uint8_t *base, uint32_t allocator,
                         uint32_t method, uint32_t r4, uint32_t r5)
  {
    PPCContext ctx = context;
    ctx.r3.u64 = allocator;
    ctx.r4.u64 = r4;
    ctx.r5.u64 = r5;
    REX_CALL_INDIRECT_FUNC(LoadU32(base, LoadU32(base, allocator) + method));
    return ctx.r3.u32;
  }

  void StoreText(const PPCContext &ctx, uint8_t *base, uint32_t file, uint32_t allocator,
                 const std::string &text)
  {
    const auto size = static_cast<uint32_t>(text.size());
    const uint32_t data = CallAllocator(ctx, base, allocator, kAllocate, size + 1, 1);
    if (!data)
      return;
    std::memcpy(base + data, text.c_str(), size + 1);
    CallAllocator(ctx, base, allocator, kFree, LoadU32(base, file + kFileData), 0);
    StoreU32(base, file + kFileData, data);
    StoreU32(base, file + kFileSize, size);
  }
} // namespace

// Loads the file r3 names into memory of the allocator r4.
REX_HOOK_RAW(sub_82C6CC68)
{
  const std::string_view path = reinterpret_cast<const char *>(base + ctx.r3.u32);
  const uint32_t allocator = ctx.r4.u32;
  __imp__sub_82C6CC68(ctx, base);
  const uint32_t file = ctx.r3.u32;
  if (!file)
    return;

  std::string text;
  for (const Edit &edit : kEdits)
  {
    if (!path.ends_with(edit.path))
      continue;
    if (text.empty())
      text.assign(reinterpret_cast<const char *>(base + LoadU32(base, file + kFileData)),
                  LoadU32(base, file + kFileSize));
    if (!edit.add(text))
      REXLOG_WARN("Menus: {} is not the expected one, an entry is missing", path);
  }
  if (!text.empty())
    StoreText(ctx, base, file, allocator, text);
}
