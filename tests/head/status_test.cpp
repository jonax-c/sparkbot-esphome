#define SPARKBOT_FACE_HOST_TEST
#include "../../components/sparkbot_head/sparkbot_face.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>
using namespace sparkbot;
using namespace sparkbot::status;
static void ppm(const char *path,const uint16_t* p) {
  std::ofstream f(path,std::ios::binary);
  f<<"P6\n240 240\n255\n";
  for(size_t i=0;i<PIXELS;++i){
    uint16_t v=(p[i]>>8)|(p[i]<<8);
    unsigned char c[]={static_cast<unsigned char>(((v>>11)&31)*255/31),
      static_cast<unsigned char>(((v>>5)&63)*255/63),static_cast<unsigned char>((v&31)*255/31)};
    f.write(reinterpret_cast<const char*>(c),3);
  }
}
int main(int argc,char**argv){
  assert(show_status("Auto",VoicePhase::Idle,false));
  for(auto p:{VoicePhase::Listening,VoicePhase::Thinking,VoicePhase::Speaking})
    assert(!show_status("Auto",p,false) && !show_status("Auto",p,true));
  assert(!show_status("Auto",VoicePhase::Idle,true));
  assert(!show_status("Face Auto",VoicePhase::Idle,false));
  assert(!show_status("Look",VoicePhase::Idle,false));
  assert(choose_face("Auto",VoicePhase::Listening,true)==Face::Ask);
  assert(choose_face("Face Auto",VoicePhase::Idle,false)==Face::Look);
  assert(choose_face("Auto",VoicePhase::Idle,true)==Face::Running);
  assert(battery_percent(NAN)==-1&&battery_percent(-1)==-1&&battery_percent(101)==-1);
  assert(battery_percent(78.2f)==78&&battery_percent(0)==0&&battery_percent(100)==100);
  assert(temperature(NAN)==UNKNOWN_TEMP && temperature(-7.8f)==-8);
  assert(temperature_unit("°C")=='C' && temperature_unit("°F")=='F'&&temperature_unit("unknown")==0);
  assert(weather_code("partlycloudy")==Weather::PartlyCloudy && weather_code("unavailable")==Weather::Unknown);
  std::vector<uint16_t> p(PIXELS+2,0xdead);
  View v;v.hour=20;v.minute=49;v.month=12;v.day=26;v.weekday=6;v.ha_online=true;
  v.weather=Weather::PartlyCloudy;v.temp=22;v.unit='C';v.head=78;v.base=46;v.base_charging=true;
  View copy=v;assert(copy==v);copy.minute++;assert(!(copy==v));
  assert(!render(v,p.data()+1,PIXELS-1));
  assert(render(v,p.data()+1,PIXELS));assert(p.front()==0xdead&&p.back()==0xdead);
  if(argc>1) ppm(argv[1],p.data()+1);
  for(int i=0;i<=static_cast<int>(Weather::Other);++i){
    v.weather=static_cast<Weather>(i);v.temp=-99;v.head=0;v.base=100;
    assert(render(v,p.data()+1,PIXELS)&&p.front()==0xdead&&p.back()==0xdead);
    v.temp=199;v.head=100;v.base=-1;
    assert(render(v,p.data()+1,PIXELS)&&p.front()==0xdead&&p.back()==0xdead);
  }
  View offline=v;clear_ha(offline);assert(!offline.ha_online&&offline.base==-1&&!offline.base_charging&&offline.head==v.head);
  v.ha_online=false;v.hour=-1;v.minute=-1;assert(render(v,p.data()+1,PIXELS));
  if(argc>2) ppm(argv[2],p.data()+1);
  std::cout<<"PASS: idle/face switching, HA weather/temperature/percentage mapping, invalid/offline states, all weather renders and guarded framebuffer\n";
}
