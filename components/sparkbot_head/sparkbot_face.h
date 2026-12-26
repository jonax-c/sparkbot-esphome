#pragma once
#include "sparkbot_face_data.h"
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <iterator>
#include <string_view>
#ifndef SPARKBOT_FACE_HOST_TEST
#include <esp_heap_caps.h>
#include "esphome/components/display/display.h"
#include "esphome/core/log.h"
#endif

namespace sparkbot {
enum class Face : uint8_t { Look, Ask, Think, Speak, Running };
enum class VoicePhase : uint8_t { Idle, Listening, Thinking, Speaking };
inline Face choose_face(std::string_view mode, VoicePhase voice, bool moving) {
  if (mode == "Look") return Face::Look;
  if (mode == "Ask") return Face::Ask;
  if (mode == "Think") return Face::Think;
  if (mode == "Speak") return Face::Speak;
  if (mode == "Running") return Face::Running;
  switch (voice) {
    case VoicePhase::Listening: return Face::Ask;
    case VoicePhase::Thinking: return Face::Think;
    case VoicePhase::Speaking: return Face::Speak;
    default: return moving ? Face::Running : Face::Look;
  }
}
inline VoicePhase &voice_phase() { static VoicePhase phase = VoicePhase::Idle; return phase; }

constexpr size_t FACE_W = 240, FACE_H = 240, FACE_PIXELS = FACE_W * FACE_H;

inline uint16_t frame_ref(Face face, uint32_t elapsed_ms) {
  using namespace sparkbot_faces;
  const auto &def = FACES[static_cast<uint8_t>(face)];
  const unsigned span = def.last - def.first + 1;
  const unsigned offset = ((uint64_t(elapsed_ms) * def.fps) / 1000u) % span;
  return FRAME_IDS[def.begin + def.first + offset];
}

// Validate and decode a generated RLE frame into wire-order RGB565 words.
// A corrupt asset never overruns or displays an incomplete buffer.
inline bool decode_face(uint16_t index, uint16_t *dst, size_t capacity) {
  using namespace sparkbot_faces;
  if (!dst || capacity < FACE_PIXELS || index >= std::size(FRAMES)) return false;
  const auto &ref = FRAMES[index];
  if (ref.offset > std::size(RUNS) || ref.count > std::size(RUNS) - ref.offset) return false;
  size_t pos = 0;
  for (size_t i = 0; i < ref.count; ++i) {
    const uint32_t run = RUNS[ref.offset + i];
    const uint16_t n = run >> 16;
    if (n == 0 || n > FACE_PIXELS - pos) return false;
    uint16_t color = static_cast<uint16_t>(run);
    // S3 is little-endian, ST7789 wire format is MSB-first.
    uint16_t wire = static_cast<uint16_t>((color >> 8) | (color << 8));
    std::fill_n(dst + pos, n, wire);
    pos += n;
  }
  return pos == FACE_PIXELS;
}

#ifndef SPARKBOT_FACE_HOST_TEST
class FacePlayer {
 public:
  void render(esphome::display::Display &lcd, Face face, uint32_t now) {
    if (lcd.is_failed()) return;
    if (!started_ || face != current_) {
      current_ = face; start_ = now; last_frame_ = UINT16_MAX; started_ = true;
    }
    const uint16_t index = frame_ref(face, uint32_t(now - start_));
    if (index == last_frame_) return;  // deduplicate identical consecutive pictures
    if (!buffer_) {
      buffer_ = static_cast<uint16_t *>(heap_caps_malloc(FACE_PIXELS * sizeof(uint16_t),
                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
      if (!buffer_) {
        if (!logged_) ESP_LOGE("sparkbot_face", "Unable to allocate frame buffer in PSRAM; skipping LCD frame");
        logged_ = true; return;
      }
    }
    if (!decode_face(index, buffer_, FACE_PIXELS)) {
      ESP_LOGE("sparkbot_face", "Invalid generated face frame"); return;
    }
    lcd.draw_pixels_at(0, 0, FACE_W, FACE_H, reinterpret_cast<const uint8_t *>(buffer_),
                     esphome::display::COLOR_BITNESS_565, true);
    last_frame_ = index;
  }
 private:
  uint16_t *buffer_{nullptr};
  uint16_t last_frame_{UINT16_MAX};
  Face current_{Face::Look};
  uint32_t start_{0};
  bool started_{false}, logged_{false};
};
inline FacePlayer &face_player() { static FacePlayer player; return player; }
#endif
}  // namespace sparkbot
