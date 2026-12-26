#include "../../components/sparkbot_head/sparkbot_motion.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string>
using sparkbot::Motion;

static bool is_neutral(const sparkbot::Frame &f) {
  return std::string(f.data()) == "x0.00y0.00";
}
static void echo(Motion& m, const sparkbot::Frame& f, uint32_t t) {
  for (char c : std::string(f.data())) m.receive(static_cast<uint8_t>(c), t);
}
static void prime(Motion& m, uint32_t t) {
  auto f = m.next_frame(t);
  assert(is_neutral(f));
  echo(m, f, t+20);
  assert(m.link_ok(t+20));
}
static void verify_stock_parser(const sparkbot::Frame& f) {
  // Stock C2 grammar: sscanf(input, "x%f y%f", &x, &y) == 2;
  float x = 1234, y = 1234;
  assert(std::sscanf(f.data(), "x%f y%f", &x, &y) == 2);
  // Stock C2 independently computes left = y+x and right = y-x.
  assert(std::fabs(x+y) <= 0.800001f);
  assert(std::fabs(y-x) <= 0.800001f);
}
int main() {
  Motion m;
  assert(!m.request(0,.35f,500,0)); // No valid chassis echo yet.
  auto f0=m.next_frame(0);
  assert(is_neutral(f0));
  m.receive('?', 1); m.receive('x', 1); m.receive('?', 1);
  assert(!m.link_ok(1));
  // Split an echo across reads; do not need a newline.
  for(size_t i=0;i<5;++i) m.receive(f0[i],10);
  for(size_t i=5;f0[i];++i) m.receive(f0[i],20);
  assert(m.link_ok(20));

  assert(m.request(0,.35f,500,20));
  auto f1=m.next_frame(100);
  assert(std::string(f1.data())=="x0.00y0.35");
  echo(m,f1,120);
  auto f2=m.next_frame(200);
  echo(m,f2,220);
  auto f3=m.next_frame(300);
  echo(m,f3,320);
  auto f4=m.next_frame(400);
  echo(m,f4,420);
  auto f5=m.next_frame(500);
  echo(m,f5,520);
  assert(is_neutral(m.next_frame(520))); // exact lease expiry
  assert(!m.active());

  // All combinations including negative axes exercise the actual sscanf grammar.
  for(int x=-120;x<=120;x+=5) for(int y=-120;y<=120;y+=5) {
    Motion t; prime(t,0);
    assert(t.request(x/100.f,y/100.f,2000,30));
    auto frame=t.next_frame(40); verify_stock_parser(frame);
    t.stop(); assert(is_neutral(t.next_frame(50)));
  }
  Motion stale;prime(stale,0);
  assert(stale.request(1,-1,1500,30));
  auto diag=stale.next_frame(100);
  assert(std::string(diag.data())=="x0.40y-0.40");
  assert(is_neutral(stale.next_frame(420))); // No echo for 400ms.
  assert(!stale.request(1,0,500,420));
  // Reattach gets a fresh echo but never resurrects the old motion.
  auto n=stale.next_frame(500); echo(stale,n,520);
  assert(stale.link_ok(521));
  assert(is_neutral(stale.next_frame(600)));

  Motion bad;prime(bad,0);
  assert(!bad.request(std::numeric_limits<float>::quiet_NaN(),1,500,30));
  assert(!bad.request(0,std::numeric_limits<float>::infinity(),500,30));
  assert(!bad.request(0,1,0,30));
  assert(!bad.request(0,1,149,30));
  assert(!bad.request_pulse(0,0.5f,std::numeric_limits<float>::quiet_NaN(),30));
  assert(!bad.request_pulse(0,0.5f,std::numeric_limits<float>::infinity(),30));
  assert(is_neutral(bad.next_frame(30)));

  Motion cap;prime(cap,0);
  assert(cap.request(0,-1,1000000,30));
  for(uint32_t t=100;t<2030;t+=100) {
    auto f=cap.next_frame(t); assert(std::string(f.data())=="x0.00y-0.80");
    echo(cap,f,t+20);
  }
  assert(is_neutral(cap.next_frame(2030)));

  Motion inhibited; prime(inhibited,0);
  assert(inhibited.request(0,.5f,500,30));
  inhibited.inhibit();
  auto idle=inhibited.next_frame(50); assert(is_neutral(idle));
  echo(inhibited,idle,70);
  assert(!inhibited.request(0,.5f,500,80));
  assert(is_neutral(inhibited.next_frame(90)));

  Motion ancient; prime(ancient,0);
  ancient.next_frame(420); // invalidate old echo before a future millis wrap
  assert(!ancient.link_ok(21));
  assert(!ancient.request(0,.5f,500,21));

  Motion wrap; prime(wrap,0xfffffff0u);
  assert(wrap.request(0, .5f, 150, 10));
  auto wf=wrap.next_frame(100);assert(std::string(wf.data())=="x0.00y0.50");
  echo(wrap,wf,120);assert(is_neutral(wrap.next_frame(160)));
  std::puts("PASS: stock parser, 2401 mixed-axis cases, echo framing, expiry, clamp, invalid values, stop, reattach & millis wrap");
}
