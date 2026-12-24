#include "catalog.h"
#include "pages.h"

namespace bodycount::settings
{
  namespace
  {
    // The settings pages are named as in launcher.toml.
    std::string Name(Page page)
    {
      switch (page)
      {
      case Page::kDisplay:
        return "Display";
      case Page::kGraphics:
        return "Graphics";
      case Page::kControls:
        return "Controls";
      case Page::kGame:
        return "Game";
      case Page::kBindings:
        return std::string(kBindingsPage);
      default:
        return "PC settings";
      }
    }

    const char *Help(Page page)
    {
      switch (page)
      {
      case Page::kDisplay:
        return "The window, the picture's shape and the frame rate.";
      case Page::kGraphics:
        return "The renderer and the picture's quality.";
      case Page::kControls:
        return "Mouse, keyboard and gamepad.";
      case Page::kGame:
        return "The game's language and what this port adds to it.";
      case Page::kSections:
        return "Back to the settings.";
      case Page::kBindings:
        return "The keys that stand for the gamepad's buttons.";
      default:
        return "";
      }
    }

    MenuRow OpenRow(std::string label, Page target)
    {
      return {std::move(label), "", Help(target), Command::kOpen, target};
    }
  } // namespace

  std::string Pages::Title() const
  {
    if (page_ == Page::kBinding || page_ == Page::kCapture)
      return session_.At(binding_).row.label;
    if (page_ == Page::kDiscard)
      return "Unsaved changes";
    return page_ == Page::kBindings ? "Key bindings" : Name(page_);
  }

  std::vector<MenuRow> Pages::SectionRows() const
  {
    std::vector<MenuRow> rows;
    for (const Page page : {Page::kDisplay, Page::kGraphics, Page::kControls, Page::kGame})
    {
      if (!session_.Page(Name(page)).empty())
        rows.push_back(OpenRow(Name(page), page));
    }
    std::string help = session_.Status();
    if (help.empty())
      help = session_.Dirty()            ? "Saves the changes to the settings files."
             : session_.PendingRestart() ? "Restart the game for the saved changes."
                                         : "Nothing to save.";
    rows.push_back({"Apply", "", help, Command::kApply});
    return rows;
  }

  std::vector<MenuRow> Pages::SettingRows() const
  {
    std::vector<MenuRow> rows;
    if (page_ == Page::kControls)
      rows.push_back(OpenRow("Key bindings", Page::kBindings));
    for (const size_t index : session_.Page(Name(page_)))
    {
      const Entry &entry = session_.At(index);
      const char *mark = entry.Pending() ? " **" : entry.Restart() ? " *" : "";
      const Command command = entry.IsBinding()                     ? Command::kEditBinding
                              : session_.LockReason(entry).empty() ? Command::kChange
                                                                   : Command::kNone;
      rows.push_back({entry.row.label, entry.ValueLabel() + mark, session_.Help(entry), command,
                      Page::kClosed, index});
    }
    return rows;
  }

  std::vector<MenuRow> Pages::Rows() const
  {
    switch (page_)
    {
    case Page::kClosed:
      return {};
    case Page::kSections:
      return SectionRows();
    case Page::kDiscard:
      return {OpenRow("Keep editing", Page::kSections),
              {"Apply", "", "Saves the changes to the settings files.", Command::kApply},
              {"Discard", "", "Forgets the changes.", Command::kDiscard}};
    case Page::kCapture:
      return {{"Press a key", "", "Press a key, a mouse button or turn the wheel. Esc cancels."}};
    case Page::kBinding:
    {
      const std::string keys = session_.At(binding_).ValueLabel();
      return {{"Replace", keys, "The next key replaces these.", Command::kReplaceKey},
              {"Add a key", "", "The next key works as well as these.", Command::kAddKey},
              {"Clear", "", "No key for this gamepad input.", Command::kClearKeys}};
    }
    default:
      return SettingRows();
    }
  }
} // namespace bodycount::settings
