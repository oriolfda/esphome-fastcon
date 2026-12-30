#include "../components/fastcon/circuit_presence.h"
#include <cassert>
using namespace esphome::fastcon;
int main() {
  using A = PowerAction;
  for (int i=0; i<1440; ++i) {
    auto rule=[i](bool up, bool right=true, bool fallback=true){
      return schedule(i,1380,360,480,up,right,fallback);
    };
    bool dawn = i>=360 && i<480;
    assert(rule(false)==((i<360||i>=1380)?A::OTHER_OFF:A::NONE));
    assert(rule(true)==(dawn?A::RIGHT:A::WARM));
    assert(rule(true,false)==(dawn?A::LEFT:A::WARM));
    assert(rule(true,false,false)==(dawn?A::NONE:A::WARM));
  }
  assert(schedule(20,300,360,480,true,true,true)==A::NONE);
  CircuitMonitor m;
  m.reset(0);
  auto &l=m.line[0];
  auto tick=[&](uint32_t t, bool bg=true){
    l.tick(t,5000,30000,bg);
  };
  tick(90000);
  assert(!l.publish && !l.scene && l.state==-1);
  m.receive(11,11,22,100000);
  tick(100001);
  assert(l.publish && !l.scene && l.state==1);
  tick(104999); assert(!l.publish);
  tick(105000); assert(l.publish && !l.scene && l.state==0);
  l.seen(110000); tick(110001);
  assert(l.state==1 && l.publish && !l.scene);
  tick(115000); assert(!l.scene && l.publish);
  tick(139999); assert(!l.scene);
  tick(140000); assert(!l.publish && l.scene && l.state==0);
  tick(140500); assert(!l.scene);
  l.seen(141000); tick(141050);
  assert(l.scene && l.publish && l.state==1);
  tick(146000); l.seen(170999); tick(171500);
  assert(l.publish && !l.scene);
  tick(176000); l.seen(200999); tick(201050);
  assert(l.publish && l.scene);
  tick(240000,false); assert(!l.publish && !l.scene);
  l.reset(250000); tick(300000); assert(!l.scene && l.state==-1);
  m.reset(0xfffffff0u);
  l.seen(0xfffffff0u); tick(50);
  tick(5000); assert(l.publish && !l.scene);
  tick(30000); assert(!l.publish && l.scene);
  assert(m.line[1].state==-1);
}
