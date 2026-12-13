// SPDX-License-Identifier: MIT
// YotasaweSniffer core: automatic front-end attenuator ranging.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace sniffer {

// Selects one of N attenuator steps so the receiver RSSI stays inside a
// trustworthy window [low_db, high_db], and reports a compensated level
// (raw + attenuation) so the display and tone are continuous across steps.
//
// Defaults are PLACEHOLDERS: the real window comes from bench measurement of the
// receiver (see docs/architecture.md, risk 1). The window must be wider than
// step_db plus a margin, otherwise a step up would drop the reading below
// low_db and the ranger would chatter. Timing is in milliseconds, not samples,
// so behaviour does not change with the RSSI sampling rate.
constexpr std::size_t kMaxRanges = 8;

struct AutoRangeConfig {
  float low_db = 20.0f;               // raw RSSI below this: want less attenuation
  float high_db = 55.0f;              // raw RSSI above this: want more attenuation
  float floor_db = 0.0f;              // raw at or below this carries no level information
  float step_db = 15.0f;              // attenuation added per range step
  std::uint8_t max_range = 5;         // 0..max_range (at most kMaxRanges-1), so 6 steps (0..75 dB)
  std::uint32_t dwell_up_ms = 60;     // overload must persist this long before stepping up
  std::uint32_t dwell_down_ms = 1500; // weak signal must persist this long before stepping down
  std::uint32_t settle_ms = 100;      // samples this soon after a change are flagged invalid
  std::uint32_t min_pause_ms = 300;   // no range change sooner than this after the last one (>= settle_ms)
  float hysteresis_margin_db = 5.0f;  // spare room a measured step must leave inside the window
};

struct AutoRangeResult {
  float level_db;      // raw sample + attenuation it was ACQUIRED with, capped at max_level_db()
  bool range_changed;  // the attenuator must be reprogrammed
  bool valid;          // false while the attenuator settles: do not use the level (peak, tone, display)
  bool over_range;     // at maximum attenuation and still above the window: level is a floor
  bool floor_limited;  // raw is at the receiver floor with attenuation applied: level is an upper bound
};

class AutoRange {
 public:
  explicit AutoRange(AutoRangeConfig cfg = {}) : cfg_(cfg) {
    if (cfg_.max_range >= kMaxRanges) cfg_.max_range = kMaxRanges - 1;
    max_range_ = cfg_.max_range;
    for (std::size_t i = 0; i < kMaxRanges; ++i) loss_[i] = cfg_.step_db * float(i);
  }

  // Install MEASURED insertion loss per range (per-unit, per-channel calibration,
  // see docs/research/04-firmware-ux.md 4.6). Returns false and leaves the current
  // table untouched if the table is empty, not non-decreasing from loss_db[0] >= 0,
  // has a non-finite entry, has the current range beyond the new table (call reset() first), or has a step so large that a step up would drop the reading below low_db
  // (the ranger would oscillate): each adjacent step must be smaller than
  // (high_db - low_db - hysteresis_margin_db). On success it replaces the nominal
  // step_db * range table and sets the number of ranges; call reset() afterwards,
  // and again on a channel change if the tables differ.
  bool set_loss_table(const float* loss_db, std::size_t n_ranges) {
    if (loss_db == nullptr || n_ranges < 1 || n_ranges > kMaxRanges) return false;
    const float max_step = cfg_.high_db - cfg_.low_db - cfg_.hysteresis_margin_db;
    for (std::size_t i = 0; i < n_ranges; ++i)
      if (!std::isfinite(loss_db[i])) return false;
    if (loss_db[0] < 0.0f) return false;
    if (range_ > n_ranges - 1) return false;  // reset() to range 0 (and move the hardware) first
    for (std::size_t i = 1; i < n_ranges; ++i) {
      const float step = loss_db[i] - loss_db[i - 1];
      if (step < 0.0f || step >= max_step) return false;
    }
    for (std::size_t i = 0; i < n_ranges; ++i) loss_[i] = loss_db[i];
    max_range_ = static_cast<std::uint8_t>(n_ranges - 1);
    return true;
  }

  // Feed one raw RSSI sample taken at the current attenuation, with a monotonic
  // millisecond clock. level_db is compensated with the attenuation in force when
  // the sample was acquired, so the published level is continuous across a range
  // change. When range_changed is true the driver must select hardware step
  // range() (the nominal setting); attenuation_db() is the MEASURED loss of that
  // step and is used only for compensation, never as the hardware command.
  // Samples within settle_ms of a change come back with valid == false and must
  // not feed the peak, tone or display, whatever the sampling interval is.
  AutoRangeResult update(float raw_db, std::uint32_t now_ms) {
    if (!std::isfinite(raw_db)) {
      // Missing reading: the dwell evidence is no longer continuous, so restart
      // it. The hardware range and the settling/pause timers are left alone.
      up_active_ = down_active_ = false;
      return {0.0f, false, false, false, false};
    }
    const float uncapped = raw_db + attenuation_db();
    const float level = uncapped < max_level_db() ? uncapped : max_level_db();
    const bool over = range_ >= max_range_ && raw_db > cfg_.high_db;
    const bool floored = range_ > 0 && raw_db <= cfg_.floor_db;

    bool changed = false;
    const bool settled = !(has_changed_ && (now_ms - last_change_ms_) < cfg_.settle_ms);
    const bool paused = has_changed_ && (now_ms - last_change_ms_) < cfg_.min_pause_ms;
    if (paused) {
      up_active_ = down_active_ = false;
    } else if (raw_db > cfg_.high_db && range_ < max_range_) {
      down_active_ = false;
      if (!up_active_) { up_active_ = true; up_since_ms_ = now_ms; }
      if (now_ms - up_since_ms_ >= cfg_.dwell_up_ms) { ++range_; changed = true; }
    } else if (raw_db < cfg_.low_db && range_ > 0) {
      up_active_ = false;
      if (!down_active_) { down_active_ = true; down_since_ms_ = now_ms; }
      if (now_ms - down_since_ms_ >= cfg_.dwell_down_ms) { --range_; changed = true; }
    } else {
      up_active_ = down_active_ = false;
    }
    if (changed) {
      up_active_ = down_active_ = false;
      has_changed_ = true;
      last_change_ms_ = now_ms;
    }
    return {level, changed, settled, over, floored};
  }

  // Highest level update() reports (higher inputs are capped and flagged over_range).
  float max_level_db() const { return loss_[max_range_] + cfg_.high_db; }

  // Return to range 0 (for example on MARK or a channel change). Returns true when
  // the attenuator hardware must be reprogrammed to range 0; settling then starts
  // at now_ms exactly as for a normal range change, so samples taken during the
  // physical transition come back with valid == false. A reset at range 0 changes
  // nothing and keeps any settling window that is still running.
  bool reset(std::uint32_t now_ms) {
    const bool hardware_change = range_ != 0;
    range_ = 0;
    up_active_ = down_active_ = false;
    if (hardware_change) {
      has_changed_ = true;
      last_change_ms_ = now_ms;
    }
    // A reset that moves nothing keeps the previous change time, so an earlier
    // settling or pause window is not cut short (a channel switch can reset twice).
    return hardware_change;
  }

  std::uint8_t range() const { return range_; }
  float attenuation_db() const { return loss_[range_]; }

 private:
  AutoRangeConfig cfg_;
  std::uint8_t range_ = 0;
  std::uint8_t max_range_ = 0;
  float loss_[kMaxRanges] = {};
  bool up_active_ = false, down_active_ = false, has_changed_ = false;
  std::uint32_t up_since_ms_ = 0, down_since_ms_ = 0, last_change_ms_ = 0;
};

}  // namespace sniffer
