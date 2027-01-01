#pragma once

#include <array>
#include <cstdint>
#include <cstddef>

namespace dxvk::stealth {

  // Same branches as HUDMainMenu::UpdateSneak, without localized text.
  inline bool hidden(bool sneaking, bool combat, bool search, bool caution, int detection) {
    return sneaking && !combat && !search && !caution && detection <= 0;
  }

  struct Shots {
    struct Shot { uintptr_t ref; bool concealed; };
    std::array<Shot, 512> history = {};
    size_t next = 0;

    void launch(uintptr_t ref, bool concealed) {
      history[next] = {ref, concealed};
      next = (next + 1) % history.size();
    }

    bool concealed(uintptr_t ref, bool fallback) const {
      if (ref)
        for (size_t i = 0; i < history.size(); ++i) {
          auto& shot = history[(next + history.size() - 1 - i) % history.size()];
          if (shot.ref == ref)
            return shot.concealed;
        }
      return fallback;
    }
  };

  struct Context {
    std::array<uintptr_t, 16> victims = {};
    size_t depth = 0;
    uintptr_t killing = 0;

    void begin(uintptr_t victim, bool concealed) {
      if (depth < victims.size())
        victims[depth] = concealed ? victim : 0;
      ++depth;
    }
    void end() {
      if (depth) --depth;
    }
    bool hit(uintptr_t victim) const {
      return victim && depth && depth <= victims.size() && victims[depth - 1] == victim;
    }
    // killing is set only for a protected player kill, including queued
    // kills. Never extend the exemption to the whole faction or frame.
    bool exemptFromCrime(uintptr_t victim) const {
      return victim && killing == victim;
    }
    bool quiet(uintptr_t victim, uintptr_t killer, uintptr_t player) const {
      return exemptFromCrime(victim) && victim != player && player && killer == player;
    }
  };

  struct Deferred {
    struct Entry { uintptr_t victim; uint32_t id; float damage; bool quiet; };
    std::array<Entry, 128> tasks = {};
    size_t next = 0;
    void put(Entry entry) {
      tasks[next] = entry;
      next = (next + 1) % tasks.size();
    }
    bool take(uintptr_t victim, uint32_t id, float damage) {
      for (size_t i = 0; i < tasks.size(); ++i) {
        auto& e = tasks[(next + i) % tasks.size()];
        if (victim && e.victim == victim && e.id == id && e.damage == damage) {
          e.victim = 0;
          return e.quiet;
        }
      }
      return false;
    }
  };

  void install();
}
