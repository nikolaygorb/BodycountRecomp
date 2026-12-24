#include "pages.h"

#include "input/capture.h"

namespace bodycount::settings
{
  void Pages::Open()
  {
    session_.Open();
    page_ = Page::kSections;
  }

  bool Pages::Back()
  {
    switch (page_)
    {
    case Page::kSections:
      page_ = session_.Dirty() ? Page::kDiscard : Page::kClosed;
      break;
    case Page::kDiscard:
    case Page::kDisplay:
    case Page::kGraphics:
    case Page::kControls:
    case Page::kGame:
      page_ = Page::kSections;
      break;
    case Page::kBindings:
      page_ = Page::kControls;
      break;
    case Page::kBinding:
      page_ = Page::kBindings;
      break;
    case Page::kCapture:
      input::Cancel();
      page_ = Page::kBinding;
      break;
    case Page::kClosed:
      break;
    }
    return page_ != Page::kClosed;
  }

  void Pages::Select(const MenuRow &row)
  {
    switch (row.command)
    {
    case Command::kNone:
      break;
    case Command::kOpen:
      page_ = row.target;
      break;
    case Command::kChange:
      session_.Move(row.entry, 1);
      break;
    case Command::kEditBinding:
      binding_ = row.entry;
      page_ = Page::kBinding;
      break;
    case Command::kReplaceKey:
      StartCapture(false);
      break;
    case Command::kAddKey:
      StartCapture(true);
      break;
    case Command::kClearKeys:
      session_.SetBinding(binding_, "", false);
      page_ = Page::kBindings;
      break;
    case Command::kApply:
      session_.Apply();
      page_ = Page::kSections;
      break;
    case Command::kDiscard:
      Open();
      break;
    }
  }

  bool Pages::Change(const MenuRow &row, int direction)
  {
    return row.command == Command::kChange && session_.Move(row.entry, direction);
  }

  void Pages::StartCapture(bool append)
  {
    append_key_ = append;
    if (input::Begin())
      page_ = Page::kCapture;
  }

  bool Pages::Update()
  {
    if (page_ != Page::kCapture)
      return false;
    const auto result = input::Take();
    if (!result)
      return false;
    if (result->key)
      session_.SetBinding(binding_, *result->key, append_key_);
    page_ = Page::kBindings;
    return true;
  }
} // namespace bodycount::settings
