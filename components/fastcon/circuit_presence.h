#pragma once
#include <cstdint>

namespace esphome::fastcon {
enum class PowerAction { NONE, OTHER_OFF, WARM, RIGHT, LEFT };
inline PowerAction schedule(int minute, int night, int morning, int day, bool up,
                            bool right_available, bool fallback) {
  if (minute < 0 || minute >= 1440 || !(morning < day && day < night))
    return PowerAction::NONE;
  if (!up) return minute >= night || minute < morning ? PowerAction::OTHER_OFF : PowerAction::NONE;
  if (minute >= morning && minute < day)
    return right_available ? PowerAction::RIGHT : (fallback ? PowerAction::LEFT : PowerAction::NONE);
  return PowerAction::WARM;
}

// No startup action. Require two separated sightings, a long absence and
// evidence the scanner is still receiving other devices before declaring OFF.
struct CircuitPresence {
  int state = -1;
  uint32_t since = 0, last = 0, first = 0;
  bool pending = false, confirmed = false;
  void reset(uint32_t now) { *this = {}; since = now; }
  void seen(uint32_t now) {
    last = now;
    if (state == 1) return;
    if (!pending || now - first > 60000) {
      first = now;
      pending = true;
    } else if (now - first >= 250) confirmed = true;
  }
  bool tick(uint32_t now, uint32_t timeout, bool background) {
    if (confirmed) {
      confirmed = pending = false;
      state = 1;
      return true;
    }
    if (pending && now - first > 60000) pending = false;
    if (state == 0 || !background || now - (state < 0 ? since : last) < timeout || pending)
      return false;
    state = 0;
    return true;
  }
};
struct CircuitMonitor {
  CircuitPresence line[2];
  uint32_t last_other = 0;
  bool traffic = false;
  void reset(uint32_t now) {
    for (auto &l : line) l.reset(now);
    traffic = false;
  }
  void receive(uint64_t a, uint64_t left, uint64_t right, uint32_t now) {
    if (a && a == left) line[0].seen(now);
    else if (a && a == right) line[1].seen(now);
    else { last_other = now; traffic = true; }
  }
  bool background(uint32_t now) {
    if (now - last_other > 15000) traffic = false;
    return traffic;
  }
};
}
