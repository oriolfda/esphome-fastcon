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

// An outage has two independent milestones. Only a sustained outage
// changes light projections or permits a scene on the next advertisement.
struct CircuitPresence {
  int state = -1;
  uint32_t last = 0, return_gap = 0;
  bool received = false, fresh = false, qualified = false;
  uint32_t start = 0, largest = 0, limit = 0;
  bool ready = false, irregular = false;
  bool publish = false, scene = false;
  void reset(uint32_t) { *this = {}; }
  void seen(uint32_t now) {
    if (!fresh && state == 0) return_gap = now - last;
    if (!received) start = now;
    else if (now - last > largest) largest = now - last;
    last = now;
    fresh = received = true;
  }
  void tick(uint32_t now, uint32_t detect, uint32_t hold, bool background, uint32_t slow = 90000) {
    publish = scene = false;
    if (limit != detect) {
      limit = detect;
      start = last;
      ready = irregular = false;
      largest = 0;
    }
    if (fresh) {
      // A sparse transmitter must never oscillate OFF/ON on each packet.
      if (state == 0 || largest > detect / 2) {
        irregular = state != 0;
        ready = false;
        start = last;
      }
      largest = 0;
      if (last - start >= 60000) {
        ready = true;
        irregular = false;
      }
      fresh = false;
      publish = state != 1;
      scene = state == 0 && (qualified || return_gap >= hold);
      qualified = false;
      state = 1;
      return;
    }
    // Never infer an OFF just because a saved address has not appeared.
    if (!received) return;
    if (state == 1 && !ready) {
      if (now - last >= detect) irregular = true;
      // Sparse beacons use a longer confirmation window, not a permanent veto.
      if (now - last < slow) return;
    }
    if (!background) return;
    const uint32_t gap = now - last;
    if (state == 1 && gap >= detect) {
      ready = false;
      state = 0;
      publish = true;
    }
    if (state == 0 && !qualified && gap >= hold) {
      qualified = scene = true;
    }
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
  bool background(uint32_t now, uint32_t after) {
    if (now - last_other > 15000) traffic = false;
    const uint32_t gap = now - after;
    if (traffic && now - last_other < gap) return true;
    // The other calibrated circuit is also evidence of a working receiver.
    for (const auto &peer : line)
      if (peer.received && now - peer.last <= 15000 && now - peer.last < gap)
        return true;
    return false;
  }
};
}
