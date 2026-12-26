#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <tuple>

namespace sparkbot::status {
constexpr int W = 240, H = 240;
constexpr size_t PIXELS = W * H;
constexpr int UNKNOWN_TEMP = 999;
enum class Weather : uint8_t { Unknown, Sunny, Night, PartlyCloudy, Cloudy, Rain, Storm, Snow, Fog, Wind, Hail, Other };
inline Weather weather_code(std::string_view s) {
  if(s=="sunny") return Weather::Sunny;
  if(s=="clear-night") return Weather::Night;
  if(s=="partlycloudy") return Weather::PartlyCloudy;
  if(s=="cloudy") return Weather::Cloudy;
  if(s=="rainy" || s=="pouring") return Weather::Rain;
  if(s=="lightning" || s=="lightning-rainy") return Weather::Storm;
  if(s=="snowy" || s=="snowy-rainy") return Weather::Snow;
  if(s=="fog") return Weather::Fog;
  if(s=="windy" || s=="windy-variant") return Weather::Wind;
  if(s=="hail") return Weather::Hail;
  if(s=="exceptional") return Weather::Other;
  return Weather::Unknown;
}
inline const char *weather_label(Weather w) {
  switch(w) {
    case Weather::Sunny: return "SUNNY";
    case Weather::Night: return "CLEAR NIGHT";
    case Weather::PartlyCloudy: return "PARTLY CLOUDY";
    case Weather::Cloudy: return "CLOUDY";
    case Weather::Rain: return "RAIN";
    case Weather::Storm: return "STORM";
    case Weather::Snow: return "SNOW";
    case Weather::Fog: return "FOG";
    case Weather::Wind: return "WINDY";
    case Weather::Hail: return "HAIL";
    case Weather::Other: return "EXCEPTIONAL";
    default: return "NO WEATHER";
  }
}
inline int battery_percent(float value) {
  if(!std::isfinite(value) || value<0.0f || value>100.0f) return -1;
  return static_cast<int>(std::lround(value));
}
inline int temperature(float value) {
  if(!std::isfinite(value) || value < -99.0f || value > 199.0f) return UNKNOWN_TEMP;
  return static_cast<int>(std::lround(value));
}
inline char temperature_unit(std::string_view value) {
  if(value=="°C" || value=="C") return 'C';
  if(value=="°F" || value=="F") return 'F';
  return 0;
}
struct View {
  int hour{-1}, minute{-1}, month{0}, day{0}, weekday{0}; // HA day_of_week 1=Sunday
  bool ha_online{false};
  Weather weather{Weather::Unknown};
  int temp{UNKNOWN_TEMP};
  char unit{0};
  int head{-1}, base{-1};
  bool base_charging{false}; // Only true from base's real CHRG# entity.
  bool operator==(const View &o) const {
    return std::tie(hour,minute,month,day,weekday,ha_online,weather,temp,unit,head,base,base_charging)
      ==std::tie(o.hour,o.minute,o.month,o.day,o.weekday,o.ha_online,o.weather,o.temp,o.unit,o.head,o.base,o.base_charging);
  }
};
inline void clear_ha(View &v) {
  v.ha_online=false; v.weather=Weather::Unknown; v.temp=UNKNOWN_TEMP; v.unit=0; v.base=-1; v.base_charging=false;
}
// Native-order value is swapped so PSRAM bytes match ST7789 big-endian RGB565.
constexpr uint16_t color(uint8_t r,uint8_t g,uint8_t b) {
  const uint16_t x=uint16_t((uint16_t(r>>3)<<11)|(uint16_t(g>>2)<<5)|(b>>3));
  return uint16_t((x>>8)|(x<<8));
}
constexpr uint16_t BG=color(11,19,31), CARD=color(24,37,54), WHITE=color(234,245,255);
constexpr uint16_t DIM=color(140,162,183), LINE=color(45,65,84), DARKSEG=color(21,33,47);
constexpr uint16_t ACCENT=color(86,221,210), GOOD=color(107,225,165), WARN=color(255,174,83);
constexpr uint16_t SKY=color(114,192,255), GOLD=color(255,204,98), CLOUD=color(190,218,236);
// Compact 5x7 native bitmap glyphs for the small display labels.
struct Glyph { char c; std::array<uint8_t,7> row; };
inline constexpr Glyph FONT[]={
 {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
 {'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},
 {'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
 {'G',{14,17,16,23,17,17,14}},{'H',{17,17,17,31,17,17,17}},
 {'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,18,18,12}},
 {'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
 {'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},
 {'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},
 {'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
 {'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},
 {'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},
 {'W',{17,17,17,21,21,27,17}},{'X',{17,17,10,4,10,17,17}},
 {'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
 {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},
 {'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},
 {'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},
 {'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},
 {'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},
 {'-',{0,0,0,31,0,0,0}},{'/',{1,1,2,4,8,16,16}},
 {'%',{17,2,4,8,16,17,0}},{'.',{0,0,0,0,0,12,12}},
 {':',{0,12,12,0,12,12,0}},{'?',{14,17,2,4,4,0,4}},
 {'*',{14,17,17,14,0,0,0}},{' ',{0,0,0,0,0,0,0}}
};
inline const Glyph &glyph(char ch) {
  for(const auto &g:FONT) if(g.c==ch) return g;
  return FONT[std::size(FONT)-3]; // question mark for unexpected labels
}
class Canvas {
 public:
  explicit Canvas(uint16_t *pixels): p_(pixels) {}
  void rect(int x,int y,int w,int h,uint16_t c) {
    int x1=std::clamp(x,0,W), y1=std::clamp(y,0,H);
    int x2=std::clamp(x+w,0,W), y2=std::clamp(y+h,0,H);
    if(x1>=x2 || y1>=y2) return;
    for(int yy=y1;yy<y2;++yy) std::fill_n(p_+yy*W+x1,x2-x1,c);
  }
  void circle(int x,int y,int r,uint16_t c) {
    for(int yy=-r;yy<=r;++yy) {
      int xx=0; while((xx+1)*(xx+1)+yy*yy<=r*r) ++xx;
      rect(x-xx,y+yy,2*xx+1,1,c);
    }
  }
  void rounded(int x,int y,int w,int h,int r,uint16_t c) {
    r=std::min({r,w/2,h/2}); if(r<=0){rect(x,y,w,h,c);return;}
    for(int dy=0;dy<h;++dy) {
      int inset=0;
      if(dy<r || dy>=h-r) {
        const int d=dy<r?r-1-dy:dy-(h-r);
        int dx=0; while((dx+1)*(dx+1)+d*d<=r*r)++dx;
        inset=r-dx;
      }
      rect(x+inset,y+dy,w-2*inset,1,c);
    }
  }
  void line(int x,int y,int x1,int y1,int t,uint16_t c) {
    int dx=std::abs(x1-x),sx=x<x1?1:-1,dy=-std::abs(y1-y),sy=y<y1?1:-1,err=dx+dy;
    while(true) {
      rect(x-t/2,y-t/2,t,t,c);
      if(x==x1 && y==y1) break;
      int e=2*err;
      if(e>=dy){err+=dy;x+=sx;}
      if(e<=dx){err+=dx;y+=sy;}
    }
  }
  static int text_width(std::string_view s,int scale) { return s.empty()?0:int(s.size())*6*scale-scale; }
  void text(int x,int y,std::string_view s,int scale,uint16_t c) {
    for(char ch:s) {
      const auto &g=glyph(ch);
      for(int row=0;row<7;++row) for(int col=0;col<5;++col)
        if(g.row[row]&(1u<<(4-col))) rect(x+col*scale,y+row*scale,scale,scale,c);
      x+=6*scale;
    }
  }
  void centered(int cx,int y,std::string_view s,int scale,uint16_t c) { text(cx-text_width(s,scale)/2,y,s,scale,c); }
 private:
  uint16_t *p_;
};
inline void digit(Canvas &c,int x,int y,int n) {
  constexpr uint8_t segs[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
  uint8_t s=n>=0 && n<=9?segs[n]:0x40;
  auto h=[&](int dy,int b){ c.rounded(x+6,y+dy,27,6,2,(s&(1<<b))?WHITE:DARKSEG); };
  auto v=[&](int dx,int dy,int b){ c.rounded(x+dx,y+dy,6,21,2,(s&(1<<b))?WHITE:DARKSEG); };
  h(0,0);v(32,7,1);v(32,33,2);h(54,3);v(0,33,4);v(0,7,5);h(27,6);
}
inline void sun(Canvas &c,int x,int y,int r) {
  c.circle(x,y,r,GOLD);
  for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j) if(i||j)
    c.line(x+i*(r+3),y+j*(r+3),x+i*(r+7),y+j*(r+7),2,GOLD);
}
inline void cloud(Canvas &c,int x,int y) {
  c.circle(x-9,y,8,CLOUD); c.circle(x+1,y-6,11,CLOUD); c.circle(x+12,y,8,CLOUD);
  c.rounded(x-17,y-1,38,12,6,CLOUD);
}
inline void weather_icon(Canvas &c, Weather w,int x,int y) {
  switch(w) {
    case Weather::Sunny:sun(c,x,y,9);break;
    case Weather::Night:c.circle(x,y,14,GOLD);c.circle(x+7,y-6,12,CARD);break;
    case Weather::PartlyCloudy:sun(c,x-8,y-7,7);cloud(c,x+2,y+4);break;
    case Weather::Cloudy:cloud(c,x,y);break;
    case Weather::Rain:case Weather::Storm:case Weather::Hail:case Weather::Snow:
      cloud(c,x,y-7);
      if(w==Weather::Storm){c.line(x+3,y+5,x-4,y+13,3,GOLD);c.line(x-4,y+13,x+4,y+13,3,GOLD);c.line(x+4,y+13,x-2,y+20,3,GOLD);}
      else for(int i=-1;i<=1;++i){int xx=x+i*10;if(w==Weather::Snow || w==Weather::Hail)c.circle(xx,y+12,2,SKY);else c.line(xx,y+7,xx-4,y+16,2,SKY);}
      break;
    case Weather::Fog: cloud(c,x,y-8); for(int i=0;i<2;++i)c.rounded(x-17+i*5,y+9+i*5,30-i*5,2,1,DIM);break;
    case Weather::Wind: for(int i=0;i<3;++i)c.rounded(x-17+i*4,y-9+i*8,35-i*6,3,1,SKY);break;
    default:c.circle(x,y,14,LINE);c.centered(x,y-7,"?",2,DIM);break;
  }
}
inline void battery_card(Canvas &c,int x,const char *label,int pct,bool charging) {
  c.rounded(x,177,106,53,9,CARD);
  c.text(x+9,184,label,1,DIM);
  if(charging)c.text(x+75,184,"CHG",1,GOOD);
  char buf[8];if(pct>=0 && pct<=100)std::snprintf(buf,sizeof(buf),"%d%%",pct);else std::strcpy(buf,"--%");
  c.text(x+9,195,buf,3,pct<0?DIM:WHITE);
  c.rounded(x+9,220,88,5,2,LINE);
  if(pct>0&&pct<=100)c.rounded(x+9,220,std::max(2,88*pct/100),5,2,pct<=20?WARN:GOOD);
}
inline bool render(const View &input,uint16_t *pixels,size_t capacity) {
  if(!pixels || capacity<PIXELS)return false;
  View v=input;if(!v.ha_online)clear_ha(v);
  Canvas c(pixels);c.rect(0,0,W,H,BG);
  c.text(12,12,"SPARKBOT",2,ACCENT);
  c.circle(189,19,3,v.ha_online?GOOD:DIM);
  c.text(197,15,v.ha_online?"HA ON":"HA OFF",1,DIM);
  c.rect(12,30,216,1,LINE);
  const bool valid_time = v.hour>=0&&v.hour<24&&v.minute>=0&&v.minute<60;
  digit(c,24,37,valid_time?v.hour/10:-1);
  digit(c,68,37,valid_time?v.hour%10:-1);
  c.rounded(116,51,6,6,2,valid_time?ACCENT:DIM);
  c.rounded(116,78,6,6,2,valid_time?ACCENT:DIM);
  digit(c,134,37,valid_time?v.minute/10:-1);
  digit(c,178,37,valid_time?v.minute%10:-1);
  constexpr const char*days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  char date[24];
  if(valid_time && v.month>=1&&v.month<=12&&v.day>=1&&v.day<=31&&v.weekday>=1&&v.weekday<=7)
    std::snprintf(date,sizeof(date),"%s %02d/%02d",days[v.weekday-1],v.month,v.day);
  else std::strcpy(date,"WAITING FOR TIME");
  c.centered(120,103,date,2,DIM);
  c.rounded(10,121,220,48,9,CARD);
  weather_icon(c,v.weather,35,143);
  char temp[8];
  if(v.temp!=UNKNOWN_TEMP&&v.temp>=-99&&v.temp<=199) {
    if(v.unit=='C'||v.unit=='F')std::snprintf(temp,sizeof(temp),"%d*%c",v.temp,v.unit);
    else std::snprintf(temp,sizeof(temp),"%d*",v.temp);
  } else std::strcpy(temp,"--");
  // Compact exceptional 3-digit/negative readings so the condition never overlaps.
  const int temp_scale=std::strlen(temp)>4?2:3;
  c.text(60, temp_scale==3?132:135, temp,temp_scale,WHITE);
  const char *label=weather_label(v.weather);
  c.text(145,140,label,1,DIM);
  battery_card(c,10,"HEAD",v.head,false);
  battery_card(c,124,"BASE",v.base,v.base_charging&&v.base>=0);
  return true;
}
}  // namespace sparkbot::status
