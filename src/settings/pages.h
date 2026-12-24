#pragma once

#include <string>
#include <vector>

#include "session.h"

namespace bodycount::settings
{
  // Pages that lead to another one come before it.
  enum class Page
  {
    kClosed,
    kSections,
    kDisplay,
    kGraphics,
    kControls,
    kGame,
    kBindings,
    kBinding,
    kCapture,
    kDiscard,
  };

  enum class Command
  {
    kNone,
    kOpen,
    kChange,
    kEditBinding,
    kReplaceKey,
    kAddKey,
    kClearKeys,
    kApply,
    kDiscard,
  };

  struct MenuRow
  {
    std::string label;
    std::string value;
    std::string help;
    Command command = Command::kNone;
    Page target = Page::kClosed; // kOpen
    size_t entry = 0;            // kChange, kEditBinding
  };

  class Pages
  {
  public:
    void Open();
    // A step back; false when the menu itself is to be left.
    bool Back();
    void Select(const MenuRow &row);
    // False when nothing changed.
    bool Change(const MenuRow &row, int direction);
    // Takes a captured key; true when the page changed.
    bool Update();

    Page Current() const { return page_; }
    std::string Title() const;
    std::vector<MenuRow> Rows() const;

  private:
    std::vector<MenuRow> SectionRows() const;
    std::vector<MenuRow> SettingRows() const;
    void StartCapture(bool append);

    Session session_;
    Page page_ = Page::kClosed;
    size_t binding_ = 0;
    bool append_key_ = false;
  };
} // namespace bodycount::settings
