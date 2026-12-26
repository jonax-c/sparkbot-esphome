#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sparkbot_base {
struct Duty { int left{0}, right{0}; };

// Wire format: original x0.00y-0.35, x0y0, w2, c-0.10.
// The original browser sends at most two decimal places.
struct Command { char type{}; int x{}, y{}; }; // hundredths
inline bool space(char c) { return c == ' ' || c == '\t'; }
inline bool number(const char *&p, const char *end, int &out) {
  bool neg=false;
  if (p!=end && (*p=='-' || *p=='+')) neg=*p++=='-';
  if (p==end || *p<'0' || *p>'9') return false;
  int n=0, digits=0;
  while (p!=end && *p>='0' && *p<='9') {
    if (++digits>2) return false;
    n=n*10+(*p++-'0');
  }
  n*=100;
  if (p!=end && *p=='.') {
    ++p;
    if (p==end || *p<'0' || *p>'9') return false;
    n+=(*p++-'0')*10;
    if (p!=end && *p>='0' && *p<='9') n+=*p++-'0';
  }
  out=neg ? -n : n;
  return true;
}
inline bool parse(const char *p, size_t len, Command &c) {
  if (!len) return false;
  const char *end=p+len;
  c={}; c.type=*p++;
  if (c.type!='x' && c.type!='w' && c.type!='c' && c.type!='d') return false;
  if (!number(p,end,c.x)) return false;
  if (c.type=='x') {
    while (p!=end && space(*p)) ++p;
    if (p==end || *p++!='y' || !number(p,end,c.y)) return false;
    if (c.x < -100 || c.x > 100 || c.y < -100 || c.y > 100) return false;
  } else if (c.type=='w') {
    if (c.x<0 || c.x>800 || c.x%100) return false;
  } else if (c.type=='c') {
    if (c.x < -100 || c.x > 100) return false;
  }
  return p==end;
}

inline constexpr const char *MODES[]={"Charging Red","Low Battery Red","White","White Blink",
   "White Breathe Slow","White Breathe Fast","Rainbow","Light Show","Sleep"};
inline const char *mode_name(int i) { return MODES[std::clamp(i,0,8)]; }
inline int mode_index(const char *s) {
  for (int i=0;i<9;++i) if (!std::strcmp(s,MODES[i])) return i;
  return 8;
}

class Core {
 public:
  static constexpr uint32_t TIMEOUT=350;
  static constexpr uint32_t IDLE=8;
  void stop(){ duty_={}; }
  void fault(){ stop(); armed_=false; seen_=false; size_=0; dropping_=true; }
  void inhibit(){ permanent_=true; block(true); }
  void block(bool active) {
    if (active || permanent_) { stop(); armed_=false; }
    blocked_=active || permanent_;
  }
  bool link(uint32_t now) const { return seen_ && uint32_t(now-motion_at_)<TIMEOUT; }
  bool tick(uint32_t now) {
    if (seen_ && !link(now)) {
      fault(); return true;
    }
    return false;
  }
  Duty duty() const { return duty_; }
  int light_mode() const { return light_; }
  void set_light(int m){ if (m>=0 && m<9) light_=m; }
  int left_trim() const { return left_trim_; }
  int right_trim() const { return right_trim_; }
  template<typename Echo>
  void receive(uint8_t b,uint32_t now,Echo &&echo) {
    // A sender does not need newline. Complete at a command boundary or idle.
    char c=static_cast<char>(b);
    if (c=='\r' || c=='\n') { finish(now,echo); dropping_=false; return; }
    if (c=='x' || c=='w' || c=='c' || c=='d') {
      if (size_) finish(now,echo);
      dropping_=false;
    } else if (dropping_) { return; }
    else if (!size_) { fault(); return; }
    if (size_>=buf_.size()) { fault(); return; }
    buf_[size_++]=c; last_=now;
  }
  template<typename Echo>
  void flush(uint32_t now,Echo &&echo) {
    if (size_ && uint32_t(now-last_)>=IDLE) { finish(now,echo); dropping_=false; }
  }
 private:
  template<typename Echo>
  void finish(uint32_t now,Echo &&echo) {
    if (!size_) return;
    Command c{};
    if (!parse(buf_.data(),size_,c)) { fault(); return; }
    echo(buf_.data(),size_); size_=0;
    if (c.type=='x') {
      seen_=true; motion_at_=now;
      if (c.x==0 && c.y==0) { stop(); armed_=!blocked_; return; }
      if (!armed_ || blocked_) { stop(); return; }
      // Stock differential mix, symmetric clamp (stock forgot negative clamp).
      duty_.left=std::clamp(c.y+c.x,-100,100)*left_trim_/1000;
      duty_.right=std::clamp(c.y-c.x,-100,100)*right_trim_/1000;
    } else if (c.type=='w') {
      set_light(c.x/100);
    } else if (c.type=='c') {
      // Original step 2.5%, lower bound corrected to 70%.
      if (c.x<0) { left_trim_=std::max(700,left_trim_-25); right_trim_=1000; }
      else if (c.x>0) { right_trim_=std::max(700,right_trim_-25); left_trim_=1000; }
      else { left_trim_=right_trim_=1000; }
    } else if (c.type=='d') {
      // Legacy unguarded multi-second dance intentionally does not drive.
      stop(); armed_=false;
    }
  }
  std::array<char,32> buf_{};
  size_t size_{0}; uint32_t last_{0}, motion_at_{0};
  bool seen_{false}, dropping_{false}, armed_{false}, blocked_{false}, permanent_{false};
  Duty duty_{}; int left_trim_{1000},right_trim_{1000},light_{8};
};
inline Core &core(){ static Core c; return c; }
}
