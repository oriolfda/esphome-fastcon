#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>
#include <cstdio>

namespace esphome::fastcon {
// Per controller. Stable output identity is independent of editable radio addresses.
// Addresses, HA indicators and derived groups are never inputs to the bit map.
template<class Output> class GroupSync {
  struct Group {
    Output *target;
    std::vector<size_t> members;
  };
  std::vector<Group> groups_;
  std::vector<Output *> lights_;
  std::vector<uint8_t> bits_;
  std::vector<uint32_t> colors_;
  bool dirty_{false};

  void assign(size_t i, bool on) {
    auto &byte = bits_[i / 8];
    const uint8_t mask = 1u << (i % 8);
    if (on) byte |= mask;
    else byte &= ~mask;
  }
  bool value(size_t i) const { return (bits_[i / 8] >> (i % 8)) & 1u; }

 public:
  void add(Output *group, Output *member) {
    size_t i = std::find(lights_.begin(), lights_.end(), member) - lights_.begin();
    if (i == lights_.size()) {
      if (i % 8 == 0) bits_.push_back(0);
      lights_.push_back(member);
      colors_.push_back(0);
    }
    for (auto &g : groups_) {
      if (g.target == group) {
        g.members.push_back(i);
        return;
      }
    }
    groups_.push_back({group, {i}});
  }

  // Display only. Never feed projected colors into LightState or the radio.
  void record_color(Output *source, uint32_t rgb_level) {
    for (const auto &g : groups_) {
      if (g.target != source) continue;
      for (auto i : g.members) colors_[i] = rgb_level;
      return;
    }
    for (size_t i = 0; i < lights_.size(); ++i)
      if (lights_[i] == source) colors_[i] = rgb_level;
  }

  // v1: up to eight named RRGGBBLL values followed by named membership masks.
  std::string display_frame() const {
    if (lights_.empty() || lights_.size() > 8) return "";
    std::string frame = "v1;";
    char hex[10];
    for (size_t i = 0; i < lights_.size(); ++i) {
      std::snprintf(hex, sizeof(hex), "%08X;", unsigned(colors_[i]));
      frame += lights_[i]->display_key;
      frame += '=';
      frame += hex;
    }
    for (const auto &g : groups_) {
      unsigned mask = 0;
      for (auto i : g.members) mask |= 1u << i;
      std::snprintf(hex, sizeof(hex), "%02X;", mask);
      frame += g.target->display_key;
      frame += '=';
      frame += hex;
    }
    return frame.size() <= 255 ? frame : "";
  }

  // Commit only accepted commands. On queue overflow restore the prior projection.
  void apply(Output *source, bool on, bool accepted = true) {
    for (const auto &g : groups_) {
      if (g.target == source) {
        if (accepted)
          for (size_t i : g.members) assign(i, on);
        dirty_ = true;
        return;
      }
    }
    for (size_t i = 0; i < lights_.size(); ++i) {
      if (lights_[i] == source) {
        if (accepted) assign(i, on);
        dirty_ = true;
        return;
      }
    }
  }

  template<class Visitor> void visit_members(Output *target, Visitor visit) const {
    for (const auto &g : groups_)
      if (g.target == target)
        for (auto i : g.members) visit(lights_[i]);
  }

  // One-way projection. Busy outputs retain their pending user commands.
  template<class Visitor> void visit_on(Visitor visit) const {
    for (size_t i = 0; i < lights_.size(); ++i)
      if (value(i)) visit(lights_[i]);
    for (const auto &g : groups_)
      if (all_on(g)) visit(g.target);
  }
  bool all_on(const Group &g) const {
    return std::all_of(g.members.begin(), g.members.end(),
        [this](size_t i) { return value(i); });
  }
  void flush() {
    if (!dirty_) return;
    dirty_ = false;
    for (size_t i = 0; i < lights_.size(); ++i)
      if (!lights_[i]->set_indicator(value(i))) dirty_ = true;
    for (auto &g : groups_) {
      if (!g.target->set_indicator(all_on(g))) dirty_ = true;
    }
  }
};
}
