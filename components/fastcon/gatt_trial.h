#pragma once
#include <cstdint>
#include <string>
namespace esphome::fastcon {
struct GattWatch {
  uint64_t address=0, target=0;
  uint32_t seen=0, since=0, checked=0;
  unsigned requested=0, actual=0;
  uint8_t type=0;
  bool pending=false, owned=false, up=false, failed=false;
  void offer(uint64_t air,uint8_t kind,uint32_t now) {
    if(owned || !air || kind>1) return;
    address=air; type=kind; seen=now; pending=true;
  }
  std::string report() const {
    if(up) return actual ? "GATT ON - " + std::to_string(actual*10) + " ms" : "GATT ON";
    if(owned) return "Connectant";
    return failed ? "Sense enllac - reintent amb anunci" : "Esperant anunci";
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
