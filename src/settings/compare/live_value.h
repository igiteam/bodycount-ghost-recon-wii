#pragma once

#include <string>

namespace bodycount::settings::compare
{
  // A cvar's other value, until Restore.
  class LiveValue
  {
  public:
    LiveValue() = default;
    ~LiveValue() { Restore(); }
    LiveValue(const LiveValue &) = delete;
    LiveValue &operator=(const LiveValue &) = delete;

    bool Set(const std::string &key, const std::string &value);
    void Restore();

  private:
    std::string key_; // empty while nothing is set
    std::string original_;
    std::string ours_;
  };
} // namespace bodycount::settings::compare
