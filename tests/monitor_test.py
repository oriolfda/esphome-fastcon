"""Run the actual interval lambda against a fake clock and two BLE clients."""
from pathlib import Path
import subprocess
import tempfile

source = Path("packages/fastcon-monitor.yaml").read_text()
tick = source.split("interval: 250ms", 1)[1].split("lambda: |-", 1)[1]
program = r"""
#include <cassert>
#include <string>
#include <cstdint>
#include <cstdio>
#define id(x) x
#define ESP_LOGI(...) ((void)0)
namespace esphome::esp32_ble_tracker { enum class ClientState {IDLE, BUSY}; }
using esphome::esp32_ble_tracker::ClientState;
using esp_ble_addr_type_t=int;
uint32_t clock_ms=0;
uint32_t millis(){return clock_ms;}
struct Sensor {
  int value=-1;
  std::string state;
  void publish_state(bool on){value=on;}
  void publish_state(const char *s){state=s;}
  void invalidate_state(){value=-1;}
} a,b,c,d;
auto *power_left=&a,*power_right=&b,*status_left=&c,*status_right=&d;
struct Client {
  bool up=false,busy=false;
  int attempts=0;
  uint64_t address=0;
  bool connected(){return up;}
  ClientState state(){return busy||up?ClientState::BUSY:ClientState::IDLE;}
  void set_address(uint64_t v){address=v;}
  void set_remote_addr_type(int){}
  void connect(){busy=true;++attempts;}
  void disconnect(){up=busy=false;}
} l,r;
auto *left_link=&l,*right_link=&r;
uint32_t seen[8]{},mesh_seen[2]{};
uint64_t targets[8]{1,2,3,4,5,6,7,8},air_mac[8]{};
int addr_types[8]{};
void tick(){
""" + tick + r"""
}
void advance(int ms) {
  for(int n=0;n<ms;n+=250) {
    clock_ms+=250; tick(); assert(!(l.busy && r.busy));
  }
}
int main(int argc,char** argv){
  assert(argc==2);
  std::string scenario=argv[1];
  advance(4000);
  assert(a.value==-1 && b.value==-1);
  if(scenario=="timeout"){
    advance(90000);
    assert(l.attempts==4 && r.attempts==4 && a.value==-1 && b.value==-1);
    return 0;
  }
  l.busy=false;l.up=true;advance(250);
  r.busy=false;r.up=true;advance(250);
  assert(a.value==1 && b.value==1);
  auto original=l.address;
  l.disconnect();
  if(scenario=="both")r.disconnect();
  advance(2000);
  assert(l.address!=original && a.value==1);
  if(scenario=="recover")mesh_seen[0]=clock_ms;
  if(scenario=="alternate"){l.busy=false;l.up=true;}
  advance(50000);
  if(scenario=="both")assert(a.value==-1 && b.value==-1);
  if(scenario=="recover" || scenario=="alternate")assert(a.value==1 && b.value==1);
  if(scenario=="off"){
    assert(a.value==0 && b.value==1);
    int attempts=l.attempts;
    advance(10000);assert(l.attempts==attempts);
    mesh_seen[0]=clock_ms;advance(250);assert(a.value==1);
  }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = str(Path(tmp) / "monitor")
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-x", "c++", "-", "-o", exe],
                   input=program, text=True, check=True)
    for case in ("off", "recover", "alternate", "both", "timeout"):
        subprocess.run([exe, case], check=True)
        print(case, "OK")
