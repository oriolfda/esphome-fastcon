#include "../components/fastcon/group_sync.h"
#include <cassert>
#include <cstdio>

struct Output {
  bool on = false;
  bool indicator_on() const { return on; }
  void set_indicator(bool value) { on = value; }
};

int main() {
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
        for (int i=0; i<8; ++i) nodes[i].on = initial & (1u<<i);
        // Poison every prior group value to catch stale or order-dependent results.
        for (int g=0; g<19; ++g) nodes[8+g].on = (initial & masks[g]) != masks[g];
        nodes[source].on = on;
        graph.apply(&nodes[source],on);
        unsigned mask = source < 8 ? 1u<<source : masks[source-8];
        unsigned expected = on ? initial|mask : initial & ~mask;
        for (int i=0; i<8; ++i) assert(nodes[i].on == bool(expected & (1u<<i)));
        for (int g=0; g<19; ++g)
          assert(nodes[8+g].on == ((expected & masks[g]) == masks[g]));
        ++cases;
      }
    }
  }
  std::printf("%u cases passed\n", cases);
}
