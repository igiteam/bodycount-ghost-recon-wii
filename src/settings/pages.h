#pragma once

#include <optional>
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
    kCompare,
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
    // `paused`: over a mission, which the comparison needs.
    void Open(bool paused);
    // A step back; false when the menu itself is to be left.
    bool Back();
    void Select(const MenuRow &row);
    // False when nothing changed.
    bool Change(const MenuRow &row, int direction);
    // Takes a captured key or the comparison's choice; true when the page changed.
    bool Update();

    Page Current() const { return page_; }
    std::string Title() const;
    std::vector<MenuRow> Rows() const;

  private:
    std::vector<MenuRow> SectionRows() const;
    std::vector<MenuRow> SettingRows() const;
    void StartCapture(bool append);
    bool TakeKey();
    bool TakeComparison();

    Session session_;
    Page page_ = Page::kClosed;
    bool paused_ = false;
    std::optional<size_t> last_changed_; // the entry
    size_t binding_ = 0;
    bool append_key_ = false;
  };
} // namespace bodycount::settings
