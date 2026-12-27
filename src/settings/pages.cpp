#include "pages.h"

#include "compare/compare.h"
#include "input/capture.h"

namespace bodycount::settings
{
  void Pages::Open(bool paused)
  {
    session_.Open();
    paused_ = paused;
    last_changed_.reset();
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
      Change(row, 1);
      break;
    case Command::kCompare:
      compare::Open(session_, last_changed_);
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
      Open(paused_);
      break;
    }
  }

  bool Pages::Change(const MenuRow &row, int direction)
  {
    if (row.command != Command::kChange)
      return false;
    last_changed_ = row.entry;
    return session_.Move(row.entry, direction);
  }

  void Pages::StartCapture(bool append)
  {
    append_key_ = append;
    if (input::Begin())
      page_ = Page::kCapture;
  }

  bool Pages::Update() { return TakeKey() || TakeComparison(); }

  bool Pages::TakeKey()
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

  bool Pages::TakeComparison()
  {
    const auto result = compare::Take();
    if (result)
      session_.Select(result->entry, result->choice);
    return result.has_value();
  }
} // namespace bodycount::settings
