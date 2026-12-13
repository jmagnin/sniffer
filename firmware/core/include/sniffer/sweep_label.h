// SPDX-License-Identifier: MIT
// YotasaweSniffer core: labels a signal as sweeping-tone (ELT-like) or plain
// carrier. LABEL ONLY: it must never mute, gate or hide a signal, because the
// ELT sweep parameters are NOT verified from primary sources (secondary source:
// downward sweep 1600 -> 300 Hz, 2-4 sweeps/s). Tune on real recordings.
#pragma once
#include <cmath>
#include <cstdint>

namespace sniffer {

enum class SignalLabel : std::uint8_t { None, Carrier, SweepTone };

struct SweepConfig {
  float restart_jump_hz = 600.0f;      // upward jump that marks a sweep restart
  std::uint32_t min_period_ms = 200;   // 5 sweeps/s
  std::uint32_t max_period_ms = 600;   // ~1.7 sweeps/s (margin around 2-4/s)
  std::uint32_t lost_after_ms = 1500;  // no sweep seen: fall back to Carrier
  std::uint8_t sweeps_to_confirm = 2;  // consecutive in-range, mutually consistent periods
  float period_tolerance = 0.20f;      // a period may differ from the previous one by this fraction
  float min_drop_hz = 500.0f;          // total gradual descent needed per sweep
  float max_down_step_hz = 300.0f;     // larger frame-to-frame fall is not a sweep
  float max_up_jitter_hz = 100.0f;     // rise above the ramp's running minimum that breaks it
};

// Input: a tone-frequency estimate (Hz) per audio frame, 0 when no tone is
// present, plus a carrier-present flag from the RSSI. Frame timing is supplied
// by the caller (frames should come every 50 ms or faster), so this runs
// identically on the laptop and on the device. A sweep is a GRADUAL descent
// (no frame-to-frame fall above max_down_step_hz) of at least min_drop_hz,
// ended by an upward jump; two tones alternating abruptly do not qualify.
class SweepLabeller {
 public:
  explicit SweepLabeller(SweepConfig cfg = {}) : cfg_(cfg) {}

  void reset() { *this = SweepLabeller(cfg_); }

  SignalLabel update(bool carrier_present, float tone_hz, std::uint32_t now_ms) {
    if (!carrier_present) {
      reset();
      return SignalLabel::None;
    }
    if (tone_hz > 0.0f) {
      if (!have_prev_) {
        start_ramp(tone_hz);
      } else {
        const float delta = tone_hz - prev_hz_;
        if (delta > cfg_.restart_jump_hz) {
          if (sweep_valid_ && (start_hz_ - low_hz_) >= cfg_.min_drop_hz) note_restart(now_ms);
          else break_chain();  // not a real sweep: partial evidence is void
          start_ramp(tone_hz);
        } else {
          if (-delta > cfg_.max_down_step_hz) sweep_valid_ = false;
          if (tone_hz < low_hz_) low_hz_ = tone_hz;
          else if (tone_hz - low_hz_ > cfg_.max_up_jitter_hz) sweep_valid_ = false;  // sustained climb
        }
      }
      prev_hz_ = tone_hz;
      have_prev_ = true;
    } else {
      // Carrier but no tone: ramp evidence cannot span a gap. An already
      // confirmed label still lives on its own hold timer (lost_after_ms).
      have_prev_ = false;
      break_chain();
    }
    if (confirmed_ && now_ms - last_confirm_ms_ > cfg_.lost_after_ms) {
      confirmed_ = false;
      good_ = 0;
    }
    return confirmed_ ? SignalLabel::SweepTone : SignalLabel::Carrier;
  }


 private:
  void start_ramp(float hz) {
    start_hz_ = low_hz_ = hz;
    sweep_valid_ = true;
  }

  void break_chain() {
    have_restart_ = false;
    good_ = 0;
  }

  void note_restart(std::uint32_t now_ms) {
    if (have_restart_) {
      std::uint32_t period = now_ms - last_restart_ms_;
      if (period >= cfg_.min_period_ms && period <= cfg_.max_period_ms) {
        // Successive periods must agree (UX doc 2.5: low jitter). A period that
        // disagrees with the previous one starts a new baseline instead.
        const bool consistent =
            good_ > 0 && std::fabs(float(period) - float(last_period_ms_)) <=
                             cfg_.period_tolerance * float(last_period_ms_);
        last_period_ms_ = period;
        if (!consistent) good_ = 0;
        if (good_ < cfg_.sweeps_to_confirm) ++good_;  // saturate, never wrap
        if (good_ >= cfg_.sweeps_to_confirm) {
          last_confirm_ms_ = now_ms;
          confirmed_ = true;
        }
      } else {
        good_ = 0;
      }
    }
    have_restart_ = true;
    last_restart_ms_ = now_ms;
  }

  SweepConfig cfg_;
  float start_hz_ = 0.0f, low_hz_ = 0.0f;
  bool sweep_valid_ = true;
  float prev_hz_ = 0.0f;
  bool have_prev_ = false;
  bool have_restart_ = false;
  bool confirmed_ = false;
  std::uint8_t good_ = 0;
  std::uint32_t last_restart_ms_ = 0;
  std::uint32_t last_period_ms_ = 0;
  std::uint32_t last_confirm_ms_ = 0;
};

}  // namespace sniffer
