#pragma once
#include <algorithm>
#include <vector>

namespace esphome::fastcon {
// Per controller. Membership follows stable outputs, never editable BLE addresses.
template<class Output> class GroupSync {
  struct Group {
    Output *target;
    std::vector<Output *> members;
  };
  std::vector<Group> groups_;
 public:
  void add(Output *group, Output *member) {
    for (auto &g : groups_) {
      if (g.target == group) {
        g.members.push_back(member);
        return;
      }
    }
    groups_.push_back({group, {member}});
  }

  // Only called after a physical command is queued. A projection must never
  // invoke a light call, otherwise overlapping groups can send more BLE writes.
  void apply(Output *source, bool on) {
    for (auto &g : groups_) {
      if (g.target == source) {
        for (auto *m : g.members) m->set_indicator(on);
        break;
      }
    }
    for (auto &g : groups_) {
      const bool all_on = std::all_of(g.members.begin(), g.members.end(),
          [](Output *m) { return m->indicator_on(); });
      g.target->set_indicator(all_on);
    }
  }
};
}
