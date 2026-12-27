// SPDX-License-Identifier: MIT
// YotasaweSniffer core: RSSI smoothing in dB. No heap, no exceptions, no hardware.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace sniffer {

// Median-of-5 (kills single-sample spikes) followed by a fast-attack /
// slow-release one-pole filter (follows a rising signal quickly, decays slowly).
// The filter is specified by TIME CONSTANTS and the sampling interval, so its
// response in seconds does not change with the RSSI rate. Defaults follow
// docs/firmware-ux.md section 6 (RssiFilter) (display path: attack about 60-100 ms,
// release about 400-800 ms). Make a second instance with attack_tau_ms = 30 for
// the audio pitch path. The median adds a delay of about two samples.
class RssiFilter {
 public:
  explicit RssiFilter(float sample_interval_ms = 20.0f, float attack_tau_ms = 80.0f,
                      float release_tau_ms = 600.0f)
      : attack_(coeff(sample_interval_ms, attack_tau_ms)),
        release_(coeff(sample_interval_ms, release_tau_ms)) {}

  void reset() {
    count_ = 0;
    head_ = 0;
    y_ = 0.0f;
    primed_ = false;
  }

  // False after construction or reset() until three samples have arrived, so a
  // display or tone consumer never shows a stale level from before a reset.
  bool has_value() const { return primed_; }

  // Feed one sample (dB, any consistent unit); returns the filtered value (0 and
  // has_value() == false during the first two samples after construction/reset).
  float update(float sample_db) {
    ring_[head_] = sample_db;
    head_ = (head_ + 1) % ring_.size();
    if (count_ < ring_.size()) ++count_;

    // Warm-up: publish nothing until a 3-sample majority exists, so one spike
    // right after a reset can never seed the output (has_value() stays false).
    if (count_ < 3) return y_;

    std::array<float, 5> tmp = ring_;
    std::sort(tmp.begin(), tmp.begin() + count_);
    float med = tmp[count_ / 2];

    if (!primed_) {
      y_ = med;
      primed_ = true;
    } else {
      float k = (med > y_) ? attack_ : release_;
      y_ += k * (med - y_);
    }
    return y_;
  }

  float value() const { return y_; }

 private:
  static float coeff(float dt_ms, float tau_ms) {
    if (tau_ms <= 0.0f || dt_ms <= 0.0f) return 1.0f;
    return 1.0f - std::exp(-dt_ms / tau_ms);
  }

  std::array<float, 5> ring_{};
  std::size_t count_ = 0;
  std::size_t head_ = 0;
  float attack_, release_;
  float y_ = 0.0f;
  bool primed_ = false;
};

}  // namespace sniffer
