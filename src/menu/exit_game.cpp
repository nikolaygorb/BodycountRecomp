#include "exit_game.h"

#include <cstdint>
#include <mutex>

#include <rex/hook.h>
#include <rex/ui/window.h>
#include <rex/ui/windowed_app_context.h>

#include "guest_screen.h"
#include "xml/markup.h"

REX_EXTERN(__imp__sub_82D71040);
REX_EXTERN(sub_82C5F9E0);

namespace
{
  using bodycount::guest::LoadU32;
  using bodycount::guest::StoreU32;

  constexpr bodycount::menu::GuestId kEntryId = "exitGameBtn";

  constexpr uint32_t kNotices = 0x832D8760;
  constexpr uint32_t kFrontEndNotice = 8;
  constexpr uint32_t kPlayer = 0x8327AB0C; // the active controller at +1660
  constexpr uint32_t kTextQuestion = 0x82119D40; // PS3_BC_NETWORK_WARNQUIT, no word of progress
  constexpr uint32_t kTextOk = 0x8211850C;
  constexpr uint32_t kTextCancel = 0x82118620;
  // What NEW CAMPAIGN's notice calls. That one always passes its screen, EXIT GAME passes null.
  constexpr uint32_t kOnConfirm = 0x82D71040;
  constexpr uint32_t kOnCancel = 0x82D39508; // does nothing

  std::mutex g_window_mutex;
  rex::ui::Window *g_window = nullptr;

  void CloseWindow()
  {
    std::lock_guard lock(g_window_mutex);
    if (!g_window)
      return;
    g_window->app_context().CallInUIThreadDeferred(
        []
        {
          rex::ui::Window *window;
          {
            std::lock_guard lock(g_window_mutex);
            window = g_window;
          }
          if (window)
            window->RequestClose();
        });
  }

  void AskToExit(const PPCContext &ctx, uint8_t *base)
  {
    PPCContext call = ctx;
    call.r1.u64 = (ctx.r1.u32 - 0x100) & ~0xFu;
    call.r3.u64 = kNotices;
    call.r4.u64 = kFrontEndNotice;
    call.r5.u64 = LoadU32(base, LoadU32(base, kPlayer) + 1660);
    call.r6.u64 = kTextQuestion;
    call.r7.u64 = kTextCancel;
    call.r8.u64 = kTextOk;
    call.r9.u64 = kOnCancel;
    call.r10.u64 = 0;
    StoreU32(base, call.r1.u32 + 84, kOnConfirm);
    StoreU32(base, call.r1.u32 + 92, 0);  // its argument
    StoreU32(base, call.r1.u32 + 100, 0); // the default title
    sub_82C5F9E0(call, base);
  }
} // namespace

namespace bodycount::menu
{
  void SetExitWindow(rex::ui::Window *window)
  {
    std::lock_guard lock(g_window_mutex);
    g_window = window;
  }

  void SelectExit(const PPCContext &ctx, uint8_t *base, uint32_t element)
  {
    if (HasId(base, element + kElementId, kEntryId))
      AskToExit(ctx, base);
  }

  bool AddExitButton(std::string &layout)
  {
    constexpr int kTop = 514; // one step below OPTIONS
    return xml::InsertBefore(layout, "<xml>", "</xml>",
                             "<DrawLayer index=\"2\">\n" +
                                 xml::Button(xml::kFrontEnd, kEntryId.text, "EXIT GAME", kTop) +
                                 "</DrawLayer>\n");
  }

  bool AddExitElement(std::string &menus)
  {
    return xml::InsertBefore(menus, R"(<menu name="mainMenu")", R"(<element name="mainBtnBar")",
                             R"(<element name="exitGameBtn" composite="exitGameBtn" />)");
  }
} // namespace bodycount::menu

REX_HOOK_RAW(sub_82D71040)
{
  if (!ctx.r3.u32)
    CloseWindow();
  __imp__sub_82D71040(ctx, base);
}
