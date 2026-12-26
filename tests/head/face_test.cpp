#define SPARKBOT_FACE_HOST_TEST
#include "../../components/sparkbot_head/sparkbot_face.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace sparkbot;
int main() {
  assert(choose_face("Auto", VoicePhase::Idle, false)==Face::Look);
  assert(choose_face("Auto", VoicePhase::Idle, true)==Face::Running);
  assert(choose_face("Auto", VoicePhase::Listening, false)==Face::Ask);
  assert(choose_face("Auto", VoicePhase::Thinking, true)==Face::Think);
  assert(choose_face("Auto", VoicePhase::Speaking, true)==Face::Speak);
  assert(choose_face("Running", VoicePhase::Speaking, false)==Face::Running);
  assert(choose_face("Look", VoicePhase::Speaking, true)==Face::Look);
  assert(choose_face("Speak", VoicePhase::Idle, false)==Face::Speak);
  std::array<uint16_t,FACE_PIXELS+2> storage{};
  storage.front()=0xA55A;storage.back()=0x5AA5;
  for (uint16_t id=0;id<std::size(sparkbot_faces::FRAMES);++id) {
    assert(decode_face(id,storage.data()+1,FACE_PIXELS));
    assert(storage.front()==0xA55A && storage.back()==0x5AA5);
    auto ref=sparkbot_faces::FRAMES[id];size_t pos=1;
    for(size_t j=0;j<ref.count;j++){
      uint32_t r=sparkbot_faces::RUNS[ref.offset+j];
      uint16_t color=r&0xffff;
      uint16_t wire=uint16_t((color>>8)|(color<<8));
      for(size_t k=0;k<(r>>16);k++)assert(storage[pos++]==wire);
    }
    assert(pos==FACE_PIXELS+1);
  }
  assert(!decode_face(65535,storage.data(),FACE_PIXELS));
  assert(!decode_face(0,storage.data(),FACE_PIXELS-1));
  assert(!decode_face(0,nullptr,FACE_PIXELS));
  // At 0 ms and after the exact full animation, the loop begins at the same frame.
  for(int i=0;i<5;i++){
    auto f=static_cast<Face>(i);auto d=sparkbot_faces::FACES[i];
    assert(frame_ref(f,0)==sparkbot_faces::FRAME_IDS[d.begin+d.first]);
    for(uint32_t ms=0;ms<12000;ms+=11){
      auto frame=frame_ref(f,ms);
      unsigned expected=d.first+((uint64_t(ms)*d.fps)/1000)%(d.last-d.first+1);
      assert(frame==sparkbot_faces::FRAME_IDS[d.begin+expected]);
      assert(frame<std::size(sparkbot_faces::FRAMES));
    }
  }
  assert(sparkbot_faces::FACES[4].first==18 && sparkbot_faces::FACES[4].last==37);
  std::printf("PASS: %zu unique RGB565 frames / %zu timeline frames, all 57600 pixels, boundaries, original playback segments and auto/manual state selection\n", std::size(sparkbot_faces::FRAMES),std::size(sparkbot_faces::FRAME_IDS));
}
