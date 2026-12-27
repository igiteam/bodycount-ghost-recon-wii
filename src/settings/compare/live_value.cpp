#include "live_value.h"

#include <rex/cvar.h>
#include <rex/logging.h>

namespace bodycount::settings::compare
{
  bool LiveValue::Set(const std::string &key, const std::string &value)
  {
    Restore();
    auto original = rex::cvar::GetFlagByName(key);
    if (!rex::cvar::SetFlagByName(key, value))
      return false;
    key_ = key;
    original_ = std::move(original);
    ours_ = rex::cvar::GetFlagByName(key);
    return true;
  }

  void LiveValue::Restore()
  {
    // A value set by another overlay meanwhile stays.
    if (!key_.empty() && rex::cvar::GetFlagByName(key_) == ours_ &&
        !rex::cvar::SetFlagByName(key_, original_))
      REXLOG_ERROR("Compare graphics: could not restore {}", key_);
    key_.clear();
  }
} // namespace bodycount::settings::compare
