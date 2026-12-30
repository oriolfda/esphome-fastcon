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
  auto tick=[&](uint32_t t){return l.tick(t,75000,m.background(t));};
  m.receive(11,11,22,10);
  m.receive(11,11,22,110);
  assert(!tick(150));
  m.receive(11,11,22,800);
  assert(tick(1000)&&l.state==1);
  m.receive(33,11,22,70000);
  assert(!tick(75000));
  assert(!tick(100000)); // Radio quiet
  m.receive(33,11,22,101000);
  assert(tick(101000)&&l.state==0);
  assert(!tick(102000));
  m.receive(11,11,22,103000);
  assert(!tick(104000));
  m.receive(11,11,22,105000);
  assert(tick(106000)&&l.state==1);
  m.reset(0xfffffff0u);
  assert(l.state==-1&&!tick(500));
  m.receive(33,11,22,76000);
  assert(tick(76001)&&l.state==0);
}
