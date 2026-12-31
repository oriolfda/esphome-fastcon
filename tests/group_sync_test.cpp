#include "../components/fastcon/group_sync.h"
#include <cassert>
#include <cstdio>

struct Output {
  const char *display_key = "";
  bool on = false;
  bool busy = false;
  unsigned attempts = 0;
  bool set_indicator(bool value) {
    ++attempts;
    if (busy) return false;
    on = value;
    return true;
  }
};

int main() {
  {
    Output a, b, all, left;
    a.display_key="l1"; b.display_key="r1"; all.display_key="llum"; left.display_key="luz_1";
    esphome::fastcon::GroupSync<Output> view;
    view.add(&all,&a); view.add(&all,&b); view.add(&left,&a);
    view.record_color(&all, 0xFF000080);
    assert(view.display_frame()=="v1;l1=FF000080;r1=FF000080;llum=03;luz_1=01;");
    view.record_color(&left, 0x0000FFFF);
    view.record_color(&b, 0x00FF0040);
    assert(view.display_frame()=="v1;l1=0000FFFF;r1=00FF0040;llum=03;luz_1=01;");
    assert(!a.attempts && !b.attempts);
  }
  // Synthetic 2 x 4 grid (top row bits 0,1,4,5; bottom row 2,3,6,7).
  constexpr unsigned masks[] = {255,15,240,3,12,48,192,51,204,5,10,80,160,153,102,165,90,129,36};
  Output nodes[27];
  esphome::fastcon::GroupSync<Output> graph;
  unsigned edges = 0;
  for (int g=0; g<19; ++g)
    for (int i=0; i<8; ++i)
      if (masks[g] & (1u<<i)) {
        graph.add(&nodes[8+g], &nodes[i]);
        ++edges;
      }
  assert(edges==60);
  unsigned cases=0;
  for (unsigned initial=0; initial<256; ++initial) {
    for (int source=0; source<27; ++source) {
      for (bool on : {false,true}) {
        for (int i=0; i<8; ++i) {
          graph.apply(&nodes[i], initial & (1u<<i));
          nodes[i].on = !(initial & (1u<<i)); // corrupt every displayed input
        }
        // Poison every prior group value to catch stale or order-dependent results.
        for (int g=0; g<19; ++g) nodes[8+g].on = (initial & masks[g]) != masks[g];
        nodes[source].on = on;
        graph.apply(&nodes[source],on);
        graph.flush();
        unsigned mask = source < 8 ? 1u<<source : masks[source-8];
        unsigned expected = on ? initial|mask : initial & ~mask;
        for (int i=0; i<8; ++i) assert(nodes[i].on == bool(expected & (1u<<i)));
        for (int g=0; g<19; ++g)
          assert(nodes[8+g].on == ((expected & masks[g]) == masks[g]));
        ++cases;
      }
    }
  }
  // All off, then only the centre. LH1 must neither latch ON nor cancel L2.
  graph.apply(&nodes[8],false);
  graph.flush();
  nodes[11].on = true;
  nodes[1].busy = true;
  graph.apply(&nodes[24],true);
  graph.flush();
  assert(!nodes[11].on && !nodes[1].on);
  nodes[1].busy = false;
  graph.flush();
  assert(nodes[1].on && !nodes[11].on);
  for (int g=0; g<19; ++g)
    assert(nodes[8+g].on == (g==10 || g==11 || g==16));
  unsigned seen = 0;
  graph.visit_on([&](Output *out){ seen |= 1u << (out - nodes); });
  assert(seen == (90u | (1u<<18) | (1u<<19) | (1u<<24)));
  unsigned count = nodes[1].attempts;
  graph.flush();
  assert(nodes[1].attempts == count);
  // Dropped commands cannot leak optimistic state into the model.
  nodes[0].on = true;
  graph.apply(&nodes[0],true,false);
  graph.flush();
  assert(!nodes[0].on && !nodes[11].on);
  // A new explicit command wins over any deferred mirror.
  nodes[1].busy = true;
  graph.apply(&nodes[8],false);
  graph.flush();
  graph.apply(&nodes[1],true);
  nodes[1].busy = false;
  graph.flush();
  assert(nodes[1].on && !nodes[11].on && !nodes[24].on);
  // Multiple bytes and unlinked outputs.
  Output more[11];
  esphome::fastcon::GroupSync<Output> wide;
  for (int i=0;i<9;++i) wide.add(&more[9],&more[i]);
  wide.apply(&more[9],true);
  wide.flush();
  wide.apply(&more[8],false);
  wide.flush();
  assert(more[0].on && !more[8].on && !more[9].on && !more[10].attempts);
  std::printf("%u cases passed\n", cases);
}
