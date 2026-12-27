// SPDX-License-Identifier: MIT
// YotasaweSniffer core: peak hold and level-to-pitch mapping.
#pragma once
#include <algorithm>
#include <cstdint>

namespace sniffer {

// Peak marker per docs/firmware-ux.md section 6 (PeakHold): hold for 5 s, then decay
// about 1 dB per 3 s. A reading 20 dB or more below the peak starts a new search
// (the old peak becomes a stale reference) and replaces it. Not implemented here:
// the ~30 s without-signal reset and the reset on an attenuator step, which need
// information this class does not have; the caller must call reset() for those
// and on a channel change.
class PeakHold {
 public:
  explicit PeakHold(std::uint32_t hold_ms = 5000, float decay_db_per_s = 1.0f / 3.0f,
                    float new_search_drop_db = 20.0f)
      : hold_ms_(hold_ms), decay_db_per_s_(decay_db_per_s), drop_db_(new_search_drop_db) {}

  void update(float level_db, std::uint32_t now_ms) {
    if (!has_) {
      set(level_db, now_ms);
      return;
    }
    if (now_ms - stamp_ms_ > hold_ms_) {
      peak_ -= decay_db_per_s_ * float(now_ms - stamp_ms_ - hold_ms_) / 1000.0f;
      stamp_ms_ = now_ms - hold_ms_;  // keep decaying from here
    }
    if (level_db >= peak_ || level_db <= peak_ - drop_db_) set(level_db, now_ms);
  }
  void reset() { has_ = false; }
  bool has_peak() const { return has_; }
  float peak() const { return peak_; }

 private:
  void set(float level_db, std::uint32_t now_ms) {
    peak_ = level_db;
    stamp_ms_ = now_ms;
    has_ = true;
  }
  std::uint32_t hold_ms_;
  float decay_db_per_s_;
  float drop_db_;
  float peak_ = 0.0f;
  std::uint32_t stamp_ms_ = 0;
  bool has_ = false;
};

// Maps compensated level (dB) linearly to a search-tone pitch (Hz), clamped.
// Higher signal, higher pitch (same idea as the reference unit; clean-room code).
// max_db must cover the ranger's highest compensated level (AutoRange::max_level_db(),
// 130 dB with the placeholder defaults), or strong signals all give the same pitch.
inline float level_to_pitch_hz(float level_db, float min_db = 0.0f,
                               float max_db = 130.0f, float min_hz = 300.0f,
                               float max_hz = 2000.0f) {
  float t = (level_db - min_db) / (max_db - min_db);
  t = std::min(1.0f, std::max(0.0f, t));
  return min_hz + t * (max_hz - min_hz);
}

}  // namespace sniffer
