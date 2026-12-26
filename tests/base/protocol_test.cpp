#include "../../components/sparkbot_base/sparkbot_base_protocol.h"
#include "head_motion_v02.h"
#include <cassert>
#include <string>
#include <iostream>
using namespace sparkbot_base;
int main(){
  // Real head V0.2 frame generator, byte fragmentation and exact echo round-trip.
  Core base; sparkbot::Motion head; uint32_t now=10;
  std::string echoed;
  auto echo=[&](const char*p,size_t n){ echoed.append(p,n); for(size_t i=0;i<n;++i) head.receive(p[i],now); };
  auto transfer=[&](std::string s) {
    echoed.clear(); for(char b:s) base.receive(b,now,echo);
    now+=Core::IDLE; base.flush(now,echo); assert(echoed==s);
  };
  auto tx=[&](){ auto f=head.next_frame(now); transfer(f.data()); };
  tx(); assert(head.link_ok(now)); assert(base.link(now));
  unsigned cases=0;
  for(int x=-100;x<=100;x+=4) for(int y=-100;y<=100;y+=4) {
    now+=92; assert(head.request(x/100.f,y/100.f,500,now)); tx();
    sparkbot_base::Command c{}; assert(parse(echoed.data(),echoed.size(),c));
    assert(base.duty().left==std::clamp(c.x+c.y,-100,100));
    assert(base.duty().right==std::clamp(c.y-c.x,-100,100));
    assert(head.link_ok(now)); ++cases;
  }
  head.stop(); now+=92; tx(); assert(base.duty().left==0&&base.duty().right==0);
  // Split receive across separate loop calls with a short idle gap.
  echoed.clear();
  for (char b:std::string("x0.00")) base.receive(b,now,echo);
  now+=3; base.flush(now,echo); assert(echoed.empty());
  for (char b:std::string("y0.35")) base.receive(b,now,echo);
  now+=8; base.flush(now,echo); assert(echoed=="x0.00y0.35"&&base.duty().left==35);
  transfer("x0y0"); transfer("x-1.00y-1.00");
  assert(base.duty().left==-100 && base.duty().right==0);
  now+=350; assert(base.tick(now)); assert(!base.link(now)&&base.duty().left==0);
  transfer("x0.00y0.35"); assert(base.duty().left==0); // no automatic restart
  transfer("x0y0"); transfer("x0.00 y0.35"); assert(base.duty().left==35);
  base.block(true); assert(base.duty().left==0); transfer("x0y0"); base.block(false);
  transfer("x0.00y0.35"); assert(base.duty().left==0);
  transfer("x0y0"); transfer("x0.00y0.35"); assert(base.duty().left==35);
  transfer("w3"); assert(base.light_mode()==3); transfer("c-0.01"); assert(base.left_trim()==975);
  for(int i=0;i<30;i++) { transfer("c-0.01"); } assert(base.left_trim()==700);
  transfer("c0.00"); assert(base.left_trim()==1000&&base.right_trim()==1000);
  transfer("d1"); assert(base.duty().left==0); transfer("x0.00y0.30"); assert(base.duty().left==0);
  // Invalid inputs and partial packets cannot keep motors active.
  for(auto bad:{"xNaNy0.20","x0.00y2.00","x0.00y0.20junk","x0.00y","x0.000y0.25","w9","c12","x0.00y0.25!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"}){
    transfer("x0y0"); transfer("x0y0.35");
    echoed.clear(); for(char b:std::string(bad)) base.receive(b,now,echo);
    now+=8; base.flush(now,echo); assert(base.duty().left==0); assert(echoed.empty());
  }
  // Coalesced commands, with newline and no newline.
  transfer("x0y0x0y0.25"); assert(base.duty().left==25);
  base.inhibit(); transfer("x0y0"); transfer("x0y0.25"); assert(base.duty().left==0);
  Core wrapping; uint32_t t=0xfffffff8u;
  auto discard=[](const char*,size_t){};
  for(char b:std::string("x0y0")) wrapping.receive(b,t,discard);
  t+=8; wrapping.flush(t,discard); assert(wrapping.link(t));
  t+=350; assert(wrapping.tick(t)); assert(!wrapping.link(t));
  std::cout<<"PASS "<<cases<<" head V0.2 axis pairs, byte echo, legacy commands, malformed, timeout, interlock, wrap\n";
}
