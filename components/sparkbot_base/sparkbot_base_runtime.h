#pragma once
#include "sparkbot_base_protocol.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include <array>
#include <cmath>

namespace sparkbot_base {
class Motor {
 public:
  template<typename O>
  void apply(O *la,O *lb,O *ra,O *rb,Duty d){
    if (!ready_ || d.left!=prev_.left) track(la,lb,d.left);
    if (!ready_ || d.right!=prev_.right) track(ra,rb,d.right);
    prev_=d; ready_=true;
  }
 private:
  template<typename O>
  static void track(O *a,O *b,int speed) {
    // Clear opposite half bridge before enabling new direction.
    if (speed>=0) { b->set_level(0); a->set_level(speed/100.0f); }
    else { a->set_level(0); b->set_level(-speed/100.0f); }
  }
  bool ready_{false}; Duty prev_{};
};
inline Motor &motor(){ static Motor m; return m; }

struct RGB { uint8_t r{},g{},b{}; };
using Pixels=std::array<RGB,6>;
inline RGB white(int v){ auto b=static_cast<uint8_t>(std::clamp(v,0,255)); return {b,b,b}; }
inline RGB rainbow(uint32_t n) {
  auto t=n%768; uint8_t a=t%256;
  if(t<256) return {uint8_t(255-a),a,0};
  if(t<512) return {0,uint8_t(255-a),a};
  return {a,0,uint8_t(255-a)};
}
inline int triangular(uint32_t t,uint32_t up,uint32_t down,int max) {
  t%=up+down;
  return t<up ? int(t*max/up) : int((up+down-t)*max/down);
}
inline Pixels frame(int mode,uint32_t t) {
  Pixels p{};
  switch(mode) {
    case 0: p[1]={uint8_t(triangular(t,200,500,127)),0,0}; break;
    case 1: if(t%200>=50 && t%200<150) p[1]={63,0,0}; break;
    case 2: p.fill(white(127)); break;
    case 3: p.fill(white(t%400<200?127:0)); break;
    case 4: p.fill(white(triangular(t,1000,1000,255))); break;
    case 5: p.fill(white(triangular(t,300,200,255))); break;
    case 6: for(size_t i=0;i<p.size();++i) p[i]=rainbow((t%2000)*768/2000); break;
    case 7: { // Stock show: paired sweeps, breathe, flashes, rainbow.
      t%=6*80+50+3*500+3*700+5000;
      if(t<530) {
        if(t>=50) {
          unsigned k=(t-50)/80;
          unsigned j=k<3?k:5-k;
          if(j<3 && (t-50)%80<60) p[j]=p[j+3]=white(200);
        }
      } else if((t-=530)<1500) p.fill(white(triangular(t,300,200,255)));
      else if((t-=1500)<2100) p.fill(white(t%700<600?150:0));
      else { t-=2100; p.fill(rainbow(t*768/5000)); }
      break;
    }
    default: p.fill(white(t%5200<200?127:0)); break;
  }
  return p;
}

class Strip {
 public:
  void begin(){
    // C2 has no RMT. Use SPI2 MOSI only, like original SPI WS2812 backend.
    spi_bus_config_t bus{};
    bus.mosi_io_num=0; bus.miso_io_num=-1; bus.sclk_io_num=-1;
    bus.quadwp_io_num=-1; bus.quadhd_io_num=-1;
    bus.max_transfer_sz=64;
    if(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_DISABLED)!=ESP_OK) {
      ESP_LOGE("sparkbot_base","WS2812 SPI bus setup failed"); return;
    }
    spi_device_interface_config_t cfg{};
    cfg.clock_speed_hz=2400000; cfg.mode=0; cfg.spics_io_num=-1; cfg.queue_size=1;
    if(spi_bus_add_device(SPI2_HOST,&cfg,&dev_)!=ESP_OK) {
      ESP_LOGE("sparkbot_base","WS2812 SPI device setup failed"); return;
    }
  }
  void render(int user_mode,bool charging,bool low,uint32_t now) {
    if(!dev_) return;
    int mode=charging?0:low?1:user_mode;
    if(mode!=mode_) { mode_=mode; start_=now; }
    else if(uint32_t(now-sent_)<25) return;
    sent_=now;
    auto p=frame(mode,uint32_t(now-start_));
    // Three SPI bits per WS2812 bit: 100 (0) or 110 (1), GRB.
    // 54 payload bytes + 10 zero bytes (reset supplemented by idle gap).
    std::array<uint8_t,64> tx{}; size_t bit_index=0;
    for(auto rgb:p) for(uint8_t v:{rgb.g,rgb.r,rgb.b}) {
      for(int b=7;b>=0;--b) {
        unsigned symbol=(v&(1u<<b))?6:4;
        for(int j=2;j>=0;--j,++bit_index)
          if(symbol&(1u<<j)) tx[bit_index/8]|=uint8_t(1u<<(7-bit_index%8));
      }
    }
    spi_transaction_t tr{}; tr.length=tx.size()*8; tr.tx_buffer=tx.data();
    if(spi_device_polling_transmit(dev_,&tr)!=ESP_OK)
      ESP_LOGW("sparkbot_base","WS2812 SPI transfer failed");
  }
 private:
  spi_device_handle_t dev_{nullptr};
  int mode_{-1}; uint32_t start_{0},sent_{0};
};
inline Strip &pixels(){ static Strip s;return s; }
}
