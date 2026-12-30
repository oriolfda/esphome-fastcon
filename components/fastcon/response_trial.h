#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace esphome::fastcon {
struct ResponseTrial {
  enum Phase { IDLE, ARM, WAIT_TX, BASE, RUN, DONE, STOPPED };
  Phase phase=IDLE;
  uint32_t start=0;
  unsigned sent=0;
  std::vector<uint8_t> values;
  const char *reason="";
  struct Row {unsigned baseline=0, hits=0, sum=0; uint8_t before=0, after=0;};
  Row rows[8]{};
  bool active() const { return phase>=ARM && phase<=RUN; }
  void stop(const char *why) {phase=STOPPED; reason=why; values.clear();}
  void arm(uint32_t now) {
    *this={}; start=now; phase=ARM;
  }
  bool capture(uint32_t addr, bool group, const std::vector<uint8_t> &data, uint32_t now) {
    if(!active()) return false;
    if(phase!=ARM || now-start>=60000 || !group || addr!=229 ||
       !(data.size()==6 || data.size()==1) || !(data[0]&127)) {
      stop("Ordre diferent o fora de temps"); return false;
    }
    values=data; phase=WAIT_TX; start=now; return true;
  }
  void started(uint32_t now) {
    if(phase==WAIT_TX) {phase=BASE; start=now;}
    else if(phase==BASE || phase==RUN) {phase=RUN; ++sent; start=now;}
  }
  bool due(uint32_t now) {
    const uint32_t dt=now-start;
    if(phase==ARM && dt>=60000) stop("Temps exhaurit");
    if(phase==WAIT_TX && dt>=3000) stop("Sense emissio");
    if(phase==BASE) return dt>=40000;
    if(phase!=RUN) return false;
    if(sent==6 && dt>=5000) {phase=DONE; values.clear(); return false;}
    return dt>=10000;
  }
  void record(unsigned i,uint32_t now) {
    if(i>=8) return;
    auto &r=rows[i];
    const uint32_t dt=now-start;
    if(phase==BASE && dt>=10000 && dt<40000){
      uint8_t bit=1u<<((dt-10000)/5000);
      if(!(r.before&bit)){r.before|=bit; ++r.baseline;}
    }
    if(phase==RUN && dt<5000){
      uint8_t bit=1u<<(sent-1);
      if(!(r.after&bit)){r.after|=bit; ++r.hits; r.sum+=dt;}
    }
  }
  std::string status() const {
    switch(phase){
      case ARM: return "Canvia ara la brillantor de QA Llum (229)";
      case WAIT_TX: return "Esperant emissio";
      case BASE: return "Pausa 10 s + referencia 30 s";
      case RUN: return "Enviament "+std::to_string(sent)+"/6";
      case DONE: return "Finalitzat - base/TX/ms";
      case STOPPED: return std::string("Aturat - ")+reason;
      default: return "Preparat";
    }
  }
  std::string report(unsigned side) const {
    if(phase!=DONE) return status();
    std::string out;
    for(unsigned j=0;j<4;j++){
      auto &r=rows[side*4+j];
      if(j) out+=" | ";
      out+=side?'R':'L'; out+=char('1'+j);
      out+=" "+std::to_string(r.baseline)+"/"+std::to_string(r.hits)+"/";
      out+=r.hits?std::to_string(r.sum/r.hits):"-";
    }
    return out;
  }
};
}
