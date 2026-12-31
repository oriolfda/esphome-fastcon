#pragma once
#include <cstdint>
#include "circuit_presence.h"
#include <string>
namespace esphome::fastcon {
struct GattWatch {
  uint64_t address=0, target=0;
  uint32_t seen=0, since=0, checked=0;
  unsigned requested=0, actual=0;
  uint8_t type=0;
  bool pending=false, owned=false, up=false, failed=false;
  unsigned slot=1, attempts=0, avoid=4;
  bool returned=false;
  unsigned startup_tries=0;
  // A hint is never evidence of power. Only persist after GATT connects.
  unsigned cursor=0;
  bool direct=false;
  uint64_t hint() const {
    return up ? address | (uint64_t(type)<<48) | (uint64_t(slot)<<49) : 0;
  }
  bool prepare(uint32_t now, uint64_t saved, const Beacons &own, const Beacons &peer) {
    if (owned || powered() || now<5000 || (attempts && now-since<5000)) return false;
    const unsigned idx=unsigned(saved>>49);
    const uint64_t air=saved & 0xffffffffffffULL;
    const unsigned kind=(saved>>48)&1;
    const bool valid=air && idx<4 && (own[idx]==air || MacProbe::reverse6(own[idx])==air);
    // Magik Home lists addresses in reverse air order on this installation.
    // Prefer the learned convention and address type, then try the other type.
    while(cursor<9) {
      const unsigned n=cursor++;
      if(!n && !valid) continue;
      const unsigned j=n ? (n%4) : idx;
      const uint64_t candidate=n ? (valid && own[idx]==air ? own[j] : MacProbe::reverse6(own[j])) : air;
      const unsigned k=n ? ((valid ? kind : 0u) ^ unsigned(n>4)) : kind;
      if(!candidate || (n && valid && candidate==air && k==kind)) continue;
      bool ambiguous=false;
      for(auto other:peer)
        if(other==candidate || MacProbe::reverse6(other)==candidate) ambiguous=true;
      if(ambiguous) continue;
      address=candidate; slot=j; type=k; direct=true;
      pending=false; startup_tries=3;
      return true;
    }
    return false;
  }
  // Reuse only an address and address type actually observed this boot.
  bool can_start(uint32_t now, bool unknown) {
    if (owned || up) return false;
    if (ready(now)) return true;
    if (!unknown || returned || !address || startup_tries>=3) return false;
    if (now-seen>=180000) { startup_tries=3; pending=false; return false; }
    return startup_tries==0 || now-since >= (startup_tries==1 ? 10000u : 30000u);
  }
  void begin_attempt(uint32_t now) {
    if (!returned && startup_tries<3) ++startup_tries;
    pending=false; ++attempts; owned=true; since=now;
  }
  bool powered() const { return up || returned; }
  static bool mesh(const uint8_t *p, unsigned n) {
    while(n) {
      unsigned len=*p++;
      if(!len || len>=n) break;
      if((p[0]==8 || p[0]==9) && len>=6 && p[1]=='M' && p[2]=='E' &&
         p[3]=='S' && p[4]=='H' && p[5]=='_') return true;
      if(p[0]==0x16 && len>=3 && p[1]==0x28 && p[2]==0x18) return true;
      if(p[0]==2 || p[0]==3)
        for(unsigned j=1;j+1<len;j+=2) if(p[j]==0x28 && p[j+1]==0x18) return true;
      n-=len+1; p+=len;
    }
    return false;
  }
  // Caller has already matched the advertiser against this circuit's MACs.
  // Some proxy advertisements omit the service and name until a power cycle.
  void offer(unsigned index,uint64_t air,uint8_t kind,uint32_t now,bool mesh_packet=true) {
    if(up || !air || kind>1 || index>=4) return;
    // A MAC alone can nominate a connection, never assert power.
    if(mesh_packet) returned=true;
    if(owned) return;
    if(pending && now-seen<1200 && (index==avoid || (slot==1 && avoid!=1))) return;
    direct=false; startup_tries=0;
    slot=index; address=air; type=kind; seen=now; pending=true;
  }
  bool ready(uint32_t now) const {
    return pending && now-seen<1500 && (slot!=avoid || now-since>=2500);
  }
  void lost(uint32_t now) {
    if(up){ startup_tries=3; returned=false; attempts=0; avoid=4; }
    else avoid=slot;
    up=owned=pending=false; failed=true; actual=requested=0; since=now;
  }
  std::string report() const {
    if(up) return actual ? "GATT ON - " + std::to_string(actual*10) + " ms" : "GATT ON";
    if(returned) return owned ? "MESH ON - connectant GATT #" + std::to_string(attempts)
                              : "MESH ON - esperant GATT";
    if(owned) return "Connectant #" + std::to_string(attempts);
    return failed ? "Sense enllac - reintent amb anunci" : "Esperant anunci";
  }
};
// Serialize connection attempts, but give both circuits a chance to
// advertise before the first connect can interrupt scanning.
struct GattTurns {
  int next = 0;
  bool waiting = false;
  uint32_t started = 0;
  int pick(uint32_t now, bool left, bool right, bool both_dark) {
    if (!left && !right) { waiting = false; return -1; }
    if (both_dark && left != right) {
      if (!waiting) { waiting = true; started = now; }
      if (now - started < 600) return -1;
    }
    waiting = false;
    const int chosen = left && right ? next : (right ? 1 : 0);
    next = 1 - chosen;
    return chosen;
  }
};
struct GattTrial {
  enum Stage { REST, LISTEN, FOUND, OPENING, LINK };
  Stage stage=REST;
  unsigned choice=0;
  uint64_t address=0;
  uint8_t type=0;
  uint32_t since=0;
  std::string label, status="Preparat";
  bool active() const { return stage!=REST; }
  void finish(const char *msg) {
    status=label+msg;
    stage=REST;
  }
  void arm(unsigned selection, uint32_t now) {
    label.clear();
    choice=selection;
    stage=LISTEN;
    since=now;
    status="Esperant anunci (max 180 s)";
  }
  void found(unsigned i, uint64_t air, uint8_t kind) {
    if(stage!=LISTEN || i>=8 || (choice && choice!=i+1) || !air || kind>1) return;
    label=i<4?"L":"R";
    label+=char('1'+i%4);
    label+=" - ";
    address=air;
    type=kind;
    stage=FOUND;
  }
  void opening(uint32_t now) {
    stage=OPENING; since=now; status=label+"Connectant";
  }
  // Returns true only when the caller must request a disconnect.
  bool tick(uint32_t now, bool connected, bool idle, bool cancel) {
    if(!active()) return false;
    const auto dt=now-since;
    if(cancel) {
      bool close=(stage==OPENING || stage==LINK) && !idle;
      finish("Cancel.lat"); return close;
    }
    if(stage==LISTEN && dt>=180000) finish("Sense anunci");
    else if(stage==OPENING) {
      if(connected) {
        stage=LINK; since=now;
        status=label+"GATT OK - pots tallar I"+(label[0]=='L'?"1":"2")+" (90 s)";
      } else if(idle) finish("Intent fallit");
      else if(dt>=30000) {finish("Temps de connexio exhaurit");return true;}
    } else if(stage==LINK) {
      if(!connected) finish("GATT OK - enllac perdut");
      else if(dt>=90000) {finish("GATT OK - fi 90 s");return true;}
    }
    return false;
  }
};
}
