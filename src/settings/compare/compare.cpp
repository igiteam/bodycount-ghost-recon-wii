#include "compare.h"

#include <algorithm>
#include <memory>
#include <mutex>
#include <utility>

#include "viewer.h"

namespace bodycount::settings::compare
{
  namespace
  {
    Shared g_shared;
    std::mutex g_mutex; // of the pointer
    std::unique_ptr<Viewer> g_viewer;
  } // namespace

  void Attach(rex::ui::ImGuiDrawer *drawer, rex::ui::ImmediateDrawer *textures,
              std::function<bool()> other_overlay)
  {
    if (!drawer || !textures)
      return;
    std::lock_guard lock(g_mutex);
    g_viewer = std::make_unique<Viewer>(drawer, *textures, g_shared, std::move(other_overlay));
  }

  void Detach()
  {
    std::lock_guard lock(g_mutex);
    g_viewer.reset();
  }

  bool Open(const Session &session, std::optional<size_t> entry)
  {
    std::lock_guard lock(g_mutex);
    if (!g_viewer || Active())
      return false;
    auto options = FindOptions(session);
    if (options.empty())
      return false;
    const auto found = std::ranges::find(options, entry, [](const Option &option)
                                         { return std::optional(option.entry); });
    const size_t first = found == options.end() ? 0 : size_t(found - options.begin());
    return g_viewer->Begin(std::move(options), first);
  }

  bool Active() { return g_shared.active; }

  std::optional<Result> Take()
  {
    return Active() ? std::nullopt : std::exchange(g_shared.result, std::nullopt);
  }

  void CountFrame() { g_shared.frames.fetch_add(1, std::memory_order_relaxed); }
} // namespace bodycount::settings::compare
