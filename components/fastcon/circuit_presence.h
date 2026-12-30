#pragma once
#include <cstdint>
#include <array>
#include <string>
#include <cstdio>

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
using Beacons = std::array<uint64_t,4>;
inline bool matches(uint64_t a, uint64_t primary, const Beacons &extra) {
  if (!a || !primary) return false;
  if (a == primary) return true;
  if (extra[0] == primary)
    for (auto item : extra) if (item == a) return true;
  return false;
}
// Distinct ten-second windows avoid counting a single advertising burst as coverage.
inline void sample(uint16_t &mask, int phase, uint32_t elapsed) {
  if ((phase == 1 || phase == 2) && elapsed < 60000) mask |= 1u << (elapsed / 10000);
  if (phase == 5 && elapsed < 45000) mask |= 1u << (6 + elapsed / 10000);
}
inline bool sustained(uint16_t mask) {
  return __builtin_popcount(mask & 63u) >= 4 && (mask & 32u) &&
         (mask & (3u << 6)) && __builtin_popcount(mask >> 6) >= 2;
}
inline unsigned candidates(const uint64_t *addr, const uint8_t *flags, int size,
                           uint64_t other, const Beacons &excluded, Beacons &out, const uint16_t *windows = nullptr) {
  out.fill(0);
  unsigned n = 0;
  for (int i=0; i<size; ++i) {
    if (!addr[i] || flags[i]!=27 || matches(addr[i],other,excluded)) continue;
    if (windows && !sustained(windows[i])) continue;
    if (n < out.size()) out[n]=addr[i];
    ++n;
  }
  return n;
}
struct CircuitPresence {
  int state = -1;
  uint32_t last = 0, return_gap = 0;
  bool received = false, fresh = false, qualified = false;
  uint32_t start = 0, largest = 0, limit = 0;
  uint32_t peak = 0;
  bool ready = false, irregular = false;
  bool publish = false, scene = false;
  void reset(uint32_t) { *this = {}; }
  // Evaluate OFF once at detection, never again when the outage qualifies.
  bool schedule_due() const { return publish && (state == 0 || scene); }
  void link_tick(bool up, uint32_t now, uint32_t hold) {
    publish = scene = false;
    if (up) {
      publish = state != 1;
      scene = state == 0 && (qualified || now-last >= hold);
      qualified = false;
      state = 1;
    } else if (state == 1) {
      last = now;
      state = 0;
      publish = true;
    } else if (state == 0 && !qualified && now-last >= hold) {
      scene = qualified = true;
    }
  }
  void seen(uint32_t now) {
    if (!fresh && state == 0) return_gap = now - last;
    if (!received) start = now;
    else if (now - last > largest) largest = now - last;
    last = now;
    fresh = received = true;
  }
  uint32_t threshold() const {
    return peak * 2 > limit ? peak * 2 : limit;
  }
  void tick(uint32_t now, uint32_t detect, uint32_t hold, bool background, uint32_t slow = 90000) {
    publish = scene = false;
    if (limit != detect) {
      peak = 0;
      limit = detect;
      start = last;
      ready = irregular = false;
      largest = 0;
    }
    if (fresh) {
      // A sparse transmitter must never oscillate OFF/ON on each packet.
      if (state == 0 || (largest > detect / 2 && largest > 4500)) {
        peak = 0;
        irregular = state != 0;
        ready = false;
        start = last;
      }
      else if (largest > peak) peak = largest;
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
    if (state == 1 && gap >= threshold()) {
      ready = false;
      state = 0;
      publish = true;
    }
    if (state == 0 && !qualified && gap >= hold) {
      qualified = scene = true;
    }
  }
};
struct MacProbe {
  struct Sample {
    uint32_t count=0,last=0,peak=0;
    int match=0;
  };
  Beacons sets[2]{};
  Sample stats[8]{};
  uint32_t packets=0, latest=0, calibrated[2]{};
  uint8_t exact=0, reversed=0, embedded=0;
  static uint64_t reverse6(uint64_t a) {
    uint64_t out=0;
    for(int i=0;i<6;i++) {out=(out<<8)|(a&255); a>>=8;}
    return out;
  }
  void inspect(const uint8_t *bytes, size_t len) {
    if (!valid || !bytes || len<6) return;
    uint64_t forward=0, backward=0;
    for(size_t j=0;j<len;j++){
      forward=((forward<<8)|bytes[j])&0xffffffffffffULL;
      backward=(backward>>8)|(uint64_t(bytes[j])<<40);
      if(j<5) continue;
      for(unsigned i=0;i<8;i++){
        const auto v=sets[i/4][i%4];
        if(v==forward || v==backward) embedded|=1u<<i;
      }
    }
  }
  static std::string labels(uint8_t bits){
    std::string s;
    for(unsigned i=0;i<8;i++) if(bits&(1u<<i)){
      s+=i<4?'L':'R'; s+=char('1'+i%4);
    }
    return bits?s:"-";
  }
  std::string summary(uint32_t now) const {
    char buf[128];
    std::snprintf(buf,sizeof(buf),"RX %lu (%lus) | C1 %lu C2 %lu | ",
        (unsigned long)packets,(unsigned long)(packets?(now-latest)/1000:0),
        (unsigned long)calibrated[0],(unsigned long)calibrated[1]);
    if(!valid) return std::string(buf)+"Calen 8 MAC";
    return std::string(buf)+"MAC "+labels(exact)+" | INV "+labels(reversed)+" | DADES "+labels(embedded);
  }
  bool valid=false;
  bool configure(const std::string &s) {
    *this = {};
    if (s.size()!=103) return false;
    for (unsigned i=0;i<8;i++) {
      if (i && s[13*i-1]!=',') return false;
      uint64_t v=0;
      for(unsigned j=0;j<12;j++){
        char c=s[13*i+j];
        if(c>='A' && c<='F') c+='a'-'A';
        if(c>='0' && c<='9') v=v*16+c-'0';
        else if(c>='a' && c<='f') v=v*16+c-'a'+10;
        else return false;
      }
      if (!v || v==0xffffffffffffULL) return false;
      for(unsigned k=0;k<i;k++) if(sets[k/4][k%4]==v) return false;
      sets[i/4][i%4]=v;
    }
    return valid=true;
  }
  uint64_t observe(uint64_t a, uint32_t now, int match) {
    ++packets; latest=now;
    if(match==1 || match==2) ++calibrated[match-1];
    if (!valid) return a;
    // Prefer a literal address over its reverse. Count a packet only once.
    unsigned index=8;
    const auto rev=reverse6(a);
    for(unsigned i=0;i<8;i++) {
      if(sets[i/4][i%4]==a) {index=i; break;}
      if(sets[i/4][i%4]==rev) index=i;
    }
    if(index<8) {
      const auto i=index;
      if(sets[i/4][i%4]==a) exact|=1u<<i;
      else reversed|=1u<<i;
      a=sets[i/4][i%4];
      auto &s=stats[i];
      if(s.count && now-s.last>s.peak) s.peak=now-s.last;
      s.last=now; s.count++; s.match=match;
    }
    return a;
  }
  std::string report(unsigned side, uint32_t now) const {
    if (!valid) return "Calen 8 MAC valides";
    std::string out;
    for(unsigned i=0;i<4;i++) {
      const auto &s=stats[4*side+i];
      if(i) out+=" | ";
      out+=side?'R':'L'; out+=char('1'+i);
      if(!s.count){out+=" -";continue;}
      char buf[56];
      std::snprintf(buf,sizeof(buf)," %lu/%lus/%lums%s",(unsigned long)s.count,
        (unsigned long)((now-s.last)/1000),(unsigned long)s.peak,
        s.match==1?" C1":s.match==2?" C2":"");
      out+=buf;
    }
    return out;
  }
};
struct CircuitMonitor {
  MacProbe mac;
  CircuitPresence line[2];
  uint32_t last_other = 0;
  bool traffic = false;
  void reset(uint32_t now) {
    for (auto &l : line) l.reset(now);
    traffic = false;
  }
  void receive(uint64_t a, uint64_t left, uint64_t right, uint32_t now, const Beacons &a1 = {}, const Beacons &a2 = {}) {
    if (matches(a,left,a1)) line[0].seen(now);
    else if (matches(a,right,a2)) line[1].seen(now);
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
