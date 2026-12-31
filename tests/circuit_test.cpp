#include "../components/fastcon/gatt_trial.h"
#include "../components/fastcon/response_trial.h"
#include <initializer_list>
#include "../components/fastcon/circuit_presence.h"
#include <cassert>
using namespace esphome::fastcon;
int main() {
  {
    Beacons own{1,2,3,4}, peer{5,6,7,8};
    GattWatch w;
    assert(!w.prepare(4000,0,own,peer));
    assert(w.prepare(6000,0,own,peer) && w.slot==1 && w.address==MacProbe::reverse6(2));
    w.begin_attempt(6000);
    assert(!w.powered() && !w.hint());
    w.type=1; w.up=true;
    const auto saved=w.hint();
    GattWatch reboot;
    assert(reboot.prepare(6000,saved,own,peer));
    assert(reboot.address==w.address && reboot.type==1 && !reboot.powered());
    reboot.begin_attempt(6000); reboot.lost(7000);
    assert(!reboot.prepare(8000,saved,own,peer));
    assert(reboot.prepare(12000,saved,own,peer) && reboot.slot==2);
    reboot.offer(0,1,0,13000,true);
    assert(!reboot.direct && reboot.powered() && reboot.ready(13000));
    GattWatch stale;
    assert(stale.prepare(6000,saved,peer,own) && stale.address!=w.address);
    GattWatch silent;
    for(unsigned n=0;n<8;n++) {
      auto now=6000+n*10000;
      assert(silent.prepare(now,0,own,peer) && silent.type==n/4);
      silent.begin_attempt(now); silent.lost(now+500);
      assert(!silent.powered());
    }
    assert(!silent.prepare(100000,0,own,peer));
  }
  {
    GattWatch w;
    assert(!w.can_start(10000,true));
    w.offer(1,22,1,100,false);
    assert(!w.can_start(31000,false));
    assert(w.can_start(31000,true)); // peer held the radio
    w.begin_attempt(31000);
    assert(!w.can_start(32000,true) && !w.powered());
    w.lost(32000);
    assert(!w.can_start(41999,true) && w.can_start(42000,true));
    w.begin_attempt(42000);
    w.lost(43000);
    assert(!w.can_start(72999,true) && w.can_start(73000,true));
    w.begin_attempt(73000);
    w.lost(74000);
    assert(!w.can_start(110000,true) && !w.powered());
    w.offer(2,23,0,111000,false);
    assert(w.can_start(111001,true) && w.address==23 && w.type==0);
    assert(!w.can_start(291000,true));
    w.offer(1,22,1,292000,true);
    assert(w.powered() && w.can_start(292001,false));
  }
  {
    CircuitPresence left, right;
    left.link_tick(true,100,30000);
    right.link_tick(false,100,30000);
    assert(left.state==1 && right.state==-1);
    GattWatch r;
    r.offer(1,22,0,200,false);
    assert(r.ready(200) && !r.powered());
    right.link_tick(r.powered(),200,30000);
    assert(right.state==-1 && !right.publish);
    r.lost(300);
    assert(!r.powered());
    r.offer(2,23,0,400,false);
    assert(r.ready(400));
    r.up=true;
    right.link_tick(r.powered(),500,30000);
    assert(right.state==1 && right.publish && !right.schedule_due());
    r.lost(5000);
    right.link_tick(r.powered(),5000,30000);
    assert(right.state==0 && right.publish);
  }
  {
    GattTurns turns;
    assert(turns.pick(0,true,false,true)==-1);
    assert(turns.pick(100,true,true,true)==0);
    assert(turns.pick(200,false,false,false)==-1);
    assert(turns.pick(300,true,true,true)==1);
    assert(turns.pick(400,true,true,true)==0);
    assert(turns.pick(500,false,true,false)==1);
    assert(turns.pick(0xfffffff0u,true,false,true)==-1);
    assert(turns.pick(584,true,false,true)==0);
    GattWatch left, right;
    CircuitPresence i1, i2;
    left.offer(1,11,0,100);
    left.owned=true;
    right.offer(1,22,0,200);
    i2.link_tick(right.powered(),200,30000);
    assert(i2.publish && i2.state==1);
    left.up=true;
    i1.link_tick(left.powered(),300,30000);
    i2.link_tick(right.powered(),300,30000);
    assert(i1.state==1 && i2.state==1 && !i2.publish);
    left.lost(400);
    i1.link_tick(left.powered(),400,30000);
    i2.link_tick(right.powered(),400,30000);
    assert(i1.state==0 && i2.state==1 && !i2.publish);
  }
  {
    CircuitPresence c;
    c.link_tick(true,0,30000); assert(!c.schedule_due());
    c.link_tick(false,100,30000); assert(c.schedule_due());
    assert(schedule(23*60,1380,360,480,false,true,true)==PowerAction::OTHER_OFF);
    assert(schedule(12*60,1380,360,480,false,true,true)==PowerAction::NONE);
    c.link_tick(true,10100,30000); assert(!c.schedule_due());
    c.link_tick(false,11000,30000); assert(c.schedule_due());
    c.link_tick(false,41000,30000); assert(!c.schedule_due());
    c.link_tick(true,42000,30000); assert(c.schedule_due());
    c.link_tick(true,43000,30000); assert(!c.schedule_due());
    c.link_tick(false,44000,30000); assert(c.schedule_due());
    c.link_tick(true,74000,30000); assert(c.schedule_due());
  }
  {
    CircuitPresence line;
    line.link_tick(true,0,30000);
    line.link_tick(false,5000,30000);
    line.link_tick(false,35000,30000);
    assert(!line.schedule_due() && line.scene && schedule(23*60,1380,360,480,false,true,true)==PowerAction::OTHER_OFF);
    line.link_tick(true,40000,30000);
    assert(line.publish && line.scene && schedule(7*60,1380,360,480,true,true,true)==PowerAction::RIGHT);
    line.link_tick(true,41000,30000); assert(!line.scene);
  }
  {
    GattWatch w;
    CircuitPresence c;
    auto tick=[&](uint32_t t){ c.link_tick(w.powered(),t,30000); };
    tick(0); assert(c.state==-1);
    w.offer(0,123,0,1); tick(2); assert(c.state==1 && c.publish && !c.scene);
    w.up=w.owned=true; w.returned=false; tick(100); assert(!c.publish);
    w.lost(200); tick(200); assert(c.state==0 && c.publish);
    w.offer(3,456,0,10200); tick(10200); assert(c.state==1 && c.publish && !c.scene);
    w.owned=true; w.lost(30200); tick(30200); assert(c.state==1 && !c.publish && !c.scene);
    w.offer(1,234,0,35000); tick(35000); assert(!c.publish && !c.scene);
    w.owned=w.up=true; w.returned=false; tick(49000); assert(!c.publish && !c.scene);
    w.lost(50000); tick(50000); assert(c.state==0);
    tick(80000); assert(c.scene);
    w.offer(0,123,0,90000); tick(90000); assert(c.state==1 && c.scene && c.publish);
    w.owned=w.up=true; w.returned=false; tick(125000); assert(!c.scene && !c.publish);
  }
  {
    GattWatch w;
    uint8_t name[]={6,9,'M','E','S','H','_'}, proxy[]={3,3,0x28,0x18}, other[]={3,3,0x27,0x18};
    assert(w.mesh(name,sizeof(name)) && w.mesh(proxy,sizeof(proxy)));
    assert(!w.mesh(name,6) && !w.mesh(other,sizeof(other)));
    w.up=w.owned=true;
    w.lost(0);
    w.offer(1,123,0,10000);
    assert(w.returned && w.ready(10001));
    w.owned=true;
    w.lost(30000);
    w.offer(1,123,0,30001);
    assert(!w.ready(30002));
    w.offer(2,456,0,30003);
    assert(w.ready(30004) && w.slot==2 && w.address==456);
    assert(!w.ready(32000));
  }
  {
    CircuitPresence c;
    c.link_tick(false,0,30000); assert(c.state==-1 && !c.publish);
    c.link_tick(true,1,30000); assert(c.publish && !c.scene);
    c.link_tick(false,100,30000); assert(c.publish && !c.scene);
    c.link_tick(true,10100,30000); assert(c.publish && !c.scene);
    c.link_tick(false,11000,30000);
    c.link_tick(false,40999,30000); assert(!c.publish && !c.scene);
    c.link_tick(false,41000,30000); assert(c.scene);
    c.link_tick(false,42000,30000); assert(!c.scene);
    c.link_tick(true,43000,30000); assert(c.scene && c.publish);
    c.link_tick(true,44000,30000); assert(!c.scene && !c.publish);
  }
  {
    GattTrial g;
    g.arm(5,0);
    g.found(1,1,0); assert(g.stage==GattTrial::LISTEN);
    g.found(4,123,1); assert(g.address==123 && g.type==1);
    g.opening(100);
    assert(!g.tick(500,true,false,false) && g.status.find("I2")!=std::string::npos);
    assert(!g.tick(600,false,true,false) && !g.active());
    g.arm(0,0); g.found(0,123,0); g.opening(100);
    assert(g.tick(30100,false,false,false) && !g.active());
    g.arm(0,0); g.found(0,123,0); g.opening(100);
    g.tick(300,true,false,false); assert(g.tick(90300,true,false,false));
    g.arm(0,0); assert(!g.tick(180000,false,true,false) && !g.active());
    g.arm(0,0); g.found(0,123,0); g.opening(100);
    assert(g.tick(150,false,false,true) && !g.active());
  }
  {
    ResponseTrial r;
    r.arm(0); assert(!r.capture(229,true,{0},100) && !r.active());
    r.arm(0); assert(!r.capture(227,true,{64},100));
    r.arm(0); assert(!r.capture(229,false,{64},100));
    r.arm(0); assert(r.capture(229,true,{64},100)); r.started(101);
    assert(!r.capture(229,true,{63},102) && !r.due(50000));
    r.arm(0); assert(!r.due(60000) && !r.active());
    uint32_t base=0xffffff00u;
    r.arm(base); assert(r.capture(229,true,{192,0,0,0,255,0},base)); r.started(base);
    r.record(0,base+9999); r.record(0,base+10000); r.record(0,base+14999);
    for(unsigned i=0;i<6;i++) {
      uint32_t now=base+40000+i*10000;
      assert(!r.due(now-1) && r.due(now)); r.started(now);
      r.record(0,now+100+i*2); r.record(0,now+200); r.record(1,now+5000);
    }
    assert(!r.due(base+95000) && !r.active());
    assert(r.report(0)=="L1 1/6/105 | L2 0/0/- | L3 0/0/- | L4 0/0/-");
  }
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
  {
    uint64_t devices[]={11,12,13,14,21,22,23,24,25};
    uint8_t flags[]={27,27,27,27,27,27,7,11,27};
    Beacons b{}, other{21,22};
    assert(candidates(devices,flags,8,21,other,b)==4);
    assert(candidates(devices,flags,9,21,other,b)==5);
    assert(!matches(12,99,b) && matches(99,99,b));
    CircuitMonitor c;
    auto &left=c.line[0];
    for(unsigned i=0;i<=20;i++){
      c.receive(b[i%4],11,21,i*3000,b,other);
      left.tick(i*3000,5000,30000,true);
      assert(left.state==1 && !left.scene && c.line[1].state==-1);
    }
    assert(left.ready && left.threshold()==6000);
    c.receive(22,11,21,65000,b,other);
    left.tick(65000,5000,30000,c.background(65000,left.last));
    assert(!left.publish);
    left.tick(66000,5000,30000,c.background(66000,left.last));
    assert(left.publish && !left.scene && left.state==0);
    c.receive(14,11,21,70000,b,other);
    left.tick(70000,5000,30000,true);
    assert(left.publish && !left.scene && left.state==1);
  }
  {
    uint64_t a[]={1,2,3,4,5,6,7};
    uint8_t f[]={27,27,27,27,27,27,27};
    uint16_t w[7]{};
    Beacons b{};
    for(auto &mask:w){
      for(unsigned t=0;t<60000;t+=10000) sample(mask,t<30000?1:2,t);
      sample(mask,5,1000); sample(mask,5,1001);
      assert(!sustained(mask));
    }
    assert(candidates(a,f,7,0,{},b)==7);
    assert(candidates(a,f,7,0,{},b,w)==0);
    sample(w[5],5,30000);
    assert(candidates(a,f,7,0,{},b)==7);
    assert(candidates(a,f,7,0,{},b,w)==1);
    assert(b[0]==6 && !b[1] && !b[2] && !b[3]);
    for(auto &mask:w) sample(mask,5,20000);
    assert(candidates(a,f,7,0,{},b,w)==7);
    assert(candidates(a,f,7,1,{1,2,3,4},b,w)==3);
  }
  {
    MacProbe mac;
    std::string list;
    for(int i=1;i<=8;i++) list+=(i==1?"":std::string(","))+std::string("AA000000000")+char('0'+i);
    assert(mac.configure(list));
    {
      CircuitMonitor probe;
      auto &d=probe.mac;
      d.observe(123,1,1);
      assert(d.packets==1 && !d.valid);
      assert(d.configure(list));
      d.observe(0x0100000000aaULL,2000,1);
      d.observe(0xaa0000000008ULL,3000,2);
      uint8_t data[]={42,0xaa,0,0,0,0,2,7,0,0,0,0,0xaa};
      d.inspect(data,5); assert(!d.embedded);
      d.inspect(data,sizeof(data));
      probe.reset(3500);
      assert(d.summary(4000)=="RX 2 (1s) | C1 1 C2 1 | MAC R4 | INV L1 | DADES L2R3");
      assert(d.stats[0].count==1 && d.stats[7].count==1);
      for(unsigned i=0;i<8;i++){
        probe.reset(4000);
        const auto v=d.sets[i/4][i%4];
        auto normalized=d.observe(MacProbe::reverse6(v),4100,0);
        assert(normalized==v);
        probe.receive(normalized,d.sets[0][0],d.sets[1][0],4100,d.sets[0],d.sets[1]);
        assert(probe.line[i/4].received && !probe.line[1-i/4].received);
      }
      assert(d.stats[0].peak==2100 && d.reversed==255);
      assert(d.observe(0x551122334466ULL,4200,0)==0x551122334466ULL);
      assert(d.configure(list.substr(0,13)+"0100000000AA"+list.substr(25)));
      assert(d.observe(0x0100000000aaULL,4500,0)==0x0100000000aaULL);
      assert(d.stats[1].count==1 && !d.stats[0].count);
    }
    mac.observe(0xaa0000000001ULL,100,1);
    mac.observe(0xaa0000000001ULL,2200,1);
    mac.observe(0xaa0000000008ULL,3200,2);
    assert(mac.report(0,3200).find("L1 2/1s/2100ms C1")==0);
    assert(mac.report(1,3200).find("R4 1/0s/0ms C2")!=std::string::npos);
    assert(!mac.configure(list.substr(0,91)+list.substr(0,12)));
    assert(!mac.configure("x"+list.substr(1)));
    assert(!mac.configure("") && !mac.valid);
  }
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
  for (uint32_t gap : {5000u, 29000u, 42000u, 48000u, 89000u}) {
    const auto base=l.last;
    for(uint32_t i=1000;i<=gap;i+=1000) {
      tick(base+i); assert(!l.publish && !l.scene && l.state==1);
    }
    assert(l.irregular);
    l.seen(base+gap); tick(base+gap);
    assert(!l.publish && !l.scene && !l.ready);
  }
  {
    CircuitMonitor probe;
    auto &left=probe.line[0];
    auto check=[&](uint32_t t){
      left.tick(t,5000,30000,probe.background(t,left.last));
    };
    probe.receive(11,11,22,1000); check(1000);
    probe.receive(22,11,22,49000); check(49000);
    assert(left.state==1 && !left.scene && !left.publish);
    check(91000); // no recent traffic
    assert(left.state==1 && !left.scene && !left.publish);
    probe.receive(22,11,22,92000); check(92000);
    assert(left.state==0 && left.scene && left.publish);
    check(93000); assert(!left.scene && !left.publish);
    probe.receive(11,11,22,94000); check(94000);
    assert(left.state==1 && left.scene && left.publish);
    left.tick(154000,5000,180000,true,60000);
    assert(left.state==0 && !left.scene && left.publish);
    left.seen(155000); left.tick(155001,5000,180000,true,60000);
    assert(left.state==1 && !left.scene && left.publish);
  }
  auto stable=[&](uint32_t end){
    l.reset(end-60000);
    for(uint32_t i=0;i<=60000;i+=1000) {
      l.seen(end-60000+i); tick(end-60000+i);
      assert(!l.scene && l.state==1 && l.publish==(i==0));
    }
    assert(l.ready);
  };
  stable(400000);
  tick(404999); assert(!l.publish);
  tick(405000); assert(l.publish && !l.scene && l.state==0);
  l.seen(410000); tick(410001);
  assert(l.state==1 && l.publish && !l.scene && !l.ready);
  tick(452000); assert(!l.scene && !l.publish && l.state==1);
  stable(600000);
  tick(605000); assert(!l.scene && l.publish);
  tick(629999); assert(!l.scene);
  tick(630000); assert(!l.publish && l.scene && l.state==0);
  tick(630500); assert(!l.scene);
  l.seen(631000); tick(631050);
  assert(l.scene && l.publish && l.state==1);
  stable(800000);
  tick(805000); l.seen(829999); tick(830500);
  assert(l.publish && !l.scene);
  stable(900000);
  tick(905000); l.seen(930000); tick(930050);
  assert(l.publish && l.scene);
  stable(1000000);
  tick(1040000,false); assert(!l.publish && !l.scene);
  l.seen(1040001); tick(1040002); assert(!l.ready && !l.scene);
  m.receive(33,11,22,1050000);
  assert(!m.background(1056000,1051000));
  assert(m.background(1056000,1049000));
  stable(0xfffffff0u);
  tick(5000); assert(l.publish && !l.scene);
  tick(30000); assert(!l.publish && l.scene);
  assert(m.line[1].state==-1);
}
