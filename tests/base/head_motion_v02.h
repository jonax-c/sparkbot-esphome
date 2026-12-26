#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace sparkbot {
using Frame = std::array<char, 24>;
class Motion {
 public:
  static constexpr int MAX_AXIS_SUM = 80; // <= 80% each track, even on diagonals
  static constexpr uint32_t MAX_LEASE_MS = 2000;
  static constexpr uint32_t MIN_LEASE_MS = 150;
  static constexpr uint32_t ECHO_TIMEOUT_MS = 400;

  void stop() { x_ = y_ = 0; lease_ = 0; }

  void inhibit() { inhibited_ = true; stop(); }

  bool link_ok(uint32_t now) const {
    return seen_echo_ && uint32_t(now - echo_at_) < ECHO_TIMEOUT_MS;
  }

  // A command is a short lease. It is never kept across a disconnect.
  // x = turn, y = longitudinal. No unbounded movement.
  bool request(float x, float y, int duration_ms, uint32_t now) {
    stop();
    if (!std::isfinite(x) || !std::isfinite(y) ||
        duration_ms < static_cast<int>(MIN_LEASE_MS) || inhibited_ || !link_ok(now)) {
      return false;
    }
    x = std::clamp(x, -1.0f, 1.0f);
    y = std::clamp(y, -1.0f, 1.0f);
    int xi = static_cast<int>(std::lround(x * 100.0f));
    int yi = static_cast<int>(std::lround(y * 100.0f));
    int sum = std::abs(xi) + std::abs(yi);
    if (sum > MAX_AXIS_SUM) {
      xi = (xi * MAX_AXIS_SUM) / sum;
      yi = (yi * MAX_AXIS_SUM) / sum;
    }
    x_ = xi; y_ = yi;
    issued_at_ = now;
    lease_ = static_cast<uint32_t>(std::min(duration_ms, static_cast<int>(MAX_LEASE_MS)));
    if (x_ == 0 && y_ == 0) lease_ = 0;
    return true;
  }

  bool request_pulse(float x, float y, float duration_ms, uint32_t now) {
    if (!std::isfinite(duration_ms) || duration_ms < MIN_LEASE_MS) {
      stop(); return false;
    }
    return request(x, y, static_cast<int>(std::min(duration_ms, static_cast<float>(MAX_LEASE_MS))), now);
  }

  // A C2 echo confirms the UART round trip, not motor motion or battery charge.
  // Compare bytes with the last complete frame; partial reads are supported.
  void receive(uint8_t byte, uint32_t now) {
    if (expected_[0] == '\0') return;
    char ch = static_cast<char>(byte);
    if (ch == expected_[matched_]) {
      ++matched_;
      if (expected_[matched_] == '\0') {
        seen_echo_ = true;
        echo_at_ = now;
        matched_ = 0;
      }
    } else {
      matched_ = (ch == expected_[0]) ? 1 : 0;
    }
  }

  // Called at 100 ms intervals with a fresh millis(). Expired or lost links
  // always send neutral; no oversized burst and no delimiter needed by C2.
  Frame next_frame(uint32_t now) {
    if (!link_ok(now)) { seen_echo_ = false; stop(); }
    if (inhibited_ || (lease_ && uint32_t(now - issued_at_) >= lease_)) stop();
    Frame f = format(x_, y_);
    expected_ = f;
    matched_ = 0;
    return f;
  }
  bool active() const { return lease_ != 0 && (x_ != 0 || y_ != 0); }

  static Frame format(int x, int y) {
    Frame f{};
    // Integer hundredths, no floating point printf, no locale ambiguity.
    // Only request() can set active values; clamp defensive public use too.
    size_t i = 0;
    auto append = [&](char prefix, int v) {
      v = std::clamp(v, -MAX_AXIS_SUM, MAX_AXIS_SUM);
      f[i++] = prefix;
      if (v < 0) f[i++] = '-';
      v = std::abs(v);
      f[i++] = '0'; f[i++] = '.';
      f[i++] = static_cast<char>('0' + v / 10);
      f[i++] = static_cast<char>('0' + v % 10);
    };
    append('x', x); append('y', y);
    return f;
  }

 private:
  int x_{0}, y_{0};
  uint32_t issued_at_{0}, lease_{0};
  Frame expected_{};
  size_t matched_{0};
  bool seen_echo_{false}, inhibited_{false};
  uint32_t echo_at_{0};
};
inline Motion &motion() { static Motion instance; return instance; }
}  // namespace sparkbot
