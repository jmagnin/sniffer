// SPDX-License-Identifier: MIT
// Host tests for the YotasaweSniffer core. No framework: build with `make -C firmware test`.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "sniffer/auto_range.h"
#include "sniffer/channel.h"
#include "sniffer/peak_and_tone.h"
#include "sniffer/rssi_filter.h"
#include "sniffer/sweep_label.h"

using namespace sniffer;

static int g_failed = 0, g_run = 0;
#define CHECK(cond)                                                      \
  do {                                                                   \
    if (!(cond)) {                                                       \
      std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);      \
      ++g_failed;                                                        \
    }                                                                    \
  } while (0)
#define RUN(fn)                      \
  do {                               \
    std::printf("%s\n", #fn);        \
    ++g_run;                         \
    fn();                            \
  } while (0)

// ---------- RssiFilter ----------
static void filter_rejects_single_spike() {
  RssiFilter f;
  for (int i = 0; i < 10; ++i) f.update(40.0f);
  float y = f.update(120.0f);  // one-sample spike
  CHECK(y < 45.0f);            // median-of-5 removes it
}
static void filter_attacks_faster_than_it_releases() {
  RssiFilter up, down;
  for (int i = 0; i < 10; ++i) { up.update(20.0f); down.update(80.0f); }
  float before_up = up.value(), before_down = down.value();
  for (int i = 0; i < 8; ++i) { up.update(80.0f); down.update(20.0f); }
  float rise = up.value() - before_up;
  float fall = before_down - down.value();
  CHECK(rise > fall);
}
static float filter_after_step(float dt_ms, float t_after_ms, float from, float to) {
  RssiFilter f(dt_ms);
  for (int i = 0; i < 100; ++i) f.update(from);
  float y = from;
  for (float t = dt_ms; t <= t_after_ms + 0.01f; t += dt_ms) y = f.update(to);
  return y;
}
static void filter_response_in_seconds_does_not_depend_on_sample_rate() {
  // Release: after one release time constant (600 ms) a 80 -> 20 dB step has
  // fallen to about 37 % of the way remaining, whatever the sampling interval
  // (the median adds a couple of samples of delay, hence the tolerance).
  float y10 = filter_after_step(10.0f, 600.0f, 80.0f, 20.0f);
  float y50 = filter_after_step(50.0f, 600.0f, 80.0f, 20.0f);
  CHECK(y10 > 38.0f && y10 < 50.0f);
  CHECK(y50 > 38.0f && y50 < 52.0f);
  CHECK(std::fabs(y10 - y50) < 6.0f);
  // Attack: after one attack time constant (80 ms) a 20 -> 80 dB step is about 63 % up.
  float a10 = filter_after_step(10.0f, 100.0f, 20.0f, 80.0f);  // 80 ms + 20 ms median delay
  CHECK(a10 > 20.0f + 0.50f * 60.0f && a10 < 20.0f + 0.75f * 60.0f);
  // Release is much slower than attack in seconds, not just per sample.
  float a_fast = filter_after_step(10.0f, 200.0f, 20.0f, 80.0f);
  float r_slow = filter_after_step(10.0f, 200.0f, 80.0f, 20.0f);
  CHECK((a_fast - 20.0f) > (80.0f - r_slow));
}
static void filter_reset_clears_the_stale_value() {
  RssiFilter f;
  CHECK(!f.has_value());
  for (int i = 0; i < 6; ++i) f.update(70.0f);
  CHECK(f.has_value());
  f.reset();
  CHECK(!f.has_value());
  CHECK(f.value() == 0.0f);
  f.update(30.0f); f.update(30.0f);
  CHECK(!f.has_value());            // needs a 3-sample majority
  f.update(30.0f);
  CHECK(f.has_value());
  CHECK(f.value() == 30.0f);
}
static void filter_spike_right_after_reset_does_not_seed_the_output() {
  RssiFilter f;
  f.update(40.0f);
  CHECK(!f.has_value());
  f.update(120.0f);                 // spike on the second sample
  CHECK(!f.has_value());
  f.update(40.0f);
  CHECK(f.has_value());
  CHECK(f.value() == 40.0f);        // median of {40,120,40}
  for (int i = 0; i < 5; ++i) f.update(40.0f);
  CHECK(f.value() < 41.0f);
}

// ---------- AutoRange ----------
// Simulates a receiver whose RSSI floors at 0, sampled every 20 ms. Each sample
// is acquired at the attenuation in force at that moment. For 60 ms after a range
// change the attenuator is still settling and the receiver reports garbage (127);
// the ranger must flag those samples invalid (settle_ms = 100 covers them).
struct RangerRun {
  float max_err = 0.0f;       // worst VALID published-level error over informative samples
  int changes = 0;
  int invalid_garbage_leaked = 0;  // garbage samples that were reported valid
  std::uint32_t end_ms = 0;
  bool saw_floor_flag = false;
};
static RangerRun run_ranger(AutoRange& ar, float true_db, int samples, std::uint32_t t0 = 0,
                            const float* true_loss = nullptr) {
  RangerRun r;
  std::uint32_t settle_until = 0;
  std::uint32_t t = t0;
  for (int i = 0; i < samples; ++i, t += 20) {
    const bool transient = t < settle_until;
    float raw = true_db - (true_loss ? true_loss[ar.range()] : ar.attenuation_db());
    if (raw < 0) raw = 0;
    if (transient) raw = 127.0f;
    AutoRangeResult res = ar.update(raw, t);
    if (transient && res.valid) ++r.invalid_garbage_leaked;
    if (res.valid && !transient && raw > 0.0f)
      r.max_err = std::fmax(r.max_err, std::fabs(res.level_db - true_db));
    if (res.valid && raw <= 0.0f && res.floor_limited) r.saw_floor_flag = true;
    if (res.range_changed) { settle_until = t + 60; ++r.changes; }
  }
  r.end_ms = t;
  return r;
}
static void autorange_steps_up_on_strong_signal_and_compensates() {
  AutoRange ar;
  RangerRun r = run_ranger(ar, 90.0f, 100);
  CHECK(ar.range() >= 1);
  CHECK(r.changes >= 1);
  CHECK(r.max_err < 0.01f);  // EVERY valid published level is continuous, incl. at steps
  CHECK(r.invalid_garbage_leaked == 0);  // settling samples are never reported valid
}
static void autorange_uses_the_calibrated_loss_of_each_range() {
  const float real_loss[6] = {0, 14, 29, 43, 58, 72};  // measured: not 15 dB steps
  AutoRange nominal;                                   // still assumes 15 dB steps
  RangerRun bad = run_ranger(nominal, 90.0f, 200, 0, real_loss);
  CHECK(bad.max_err >= 1.0f);                          // the mismatch is visible
  AutoRange cal;
  cal.set_loss_table(real_loss, 6);
  RangerRun good = run_ranger(cal, 90.0f, 200, 0, real_loss);
  CHECK(cal.range() >= 1);
  CHECK(good.max_err < 0.01f);                         // continuous with the true table
  CHECK(cal.max_level_db() == 72.0f + 55.0f);
}
static void autorange_marks_samples_invalid_until_settled_at_any_rate() {
  AutoRange ar;
  AutoRangeResult r{};
  std::uint32_t t = 0;
  for (; t < 400; t += 5) {  // 5 ms sampling: strong signal forces a step up
    r = ar.update(70.0f - ar.attenuation_db(), t);
    if (r.range_changed) break;
  }
  CHECK(r.range_changed);
  std::uint32_t change_t = t;
  for (t = change_t + 5; t < change_t + 100; t += 5)
    CHECK(!ar.update(127.0f, t).valid);               // within settle_ms = 100
  CHECK(ar.update(40.0f, change_t + 100).valid);      // settled
}
static void autorange_reset_from_nonzero_range_requests_hardware_and_settles() {
  AutoRange ar;
  run_ranger(ar, 90.0f, 100);
  CHECK(ar.range() >= 1);
  CHECK(ar.reset(100000));                         // hardware must go back to range 0
  CHECK(ar.range() == 0);
  CHECK(!ar.update(127.0f, 100040).valid);         // physical transition still settling
  CHECK(ar.update(40.0f, 100100).valid);
  CHECK(!ar.reset(200000));                        // already at 0: nothing to reprogram
  CHECK(ar.update(40.0f, 200000).valid);
}
static void autorange_double_reset_keeps_the_settling_window() {
  AutoRange ar;
  run_ranger(ar, 90.0f, 100);
  CHECK(ar.range() >= 1);
  CHECK(ar.reset(300000));                         // channel switch step 1: Unknown
  CHECK(!ar.reset(300030));                        // step 2: new channel commits, no move
  CHECK(!ar.update(127.0f, 300040).valid);         // transition still settling
  CHECK(ar.update(40.0f, 300100).valid);
}
static void autorange_dropout_restarts_the_dwell() {
  AutoRange ar;
  run_ranger(ar, 90.0f, 100);
  std::uint8_t high = ar.range();
  CHECK(high >= 1);
  std::uint32_t t = 100000;
  ar.update(5.0f, t);                              // one weak reading
  for (int i = 1; i <= 100; ++i) ar.update(std::nanf(""), t + 20 * i);  // 2 s of dropouts
  AutoRangeResult r = ar.update(5.0f, t + 2020);   // weak again: dwell must restart
  CHECK(!r.range_changed);
  CHECK(ar.range() == high);
}
static void autorange_rejects_unusable_loss_tables() {
  AutoRange ar;
  const float good[3] = {0, 14, 29};
  CHECK(ar.set_loss_table(good, 3));
  CHECK(ar.max_level_db() == 29.0f + 55.0f);
  const float wide[2] = {0, 40};                      // 40 dB step cannot fit a 35 dB window
  CHECK(!ar.set_loss_table(wide, 2));
  const float shrinking[3] = {0, 15, 10};
  CHECK(!ar.set_loss_table(shrinking, 3));
  CHECK(!ar.set_loss_table(nullptr, 0));
  CHECK(!ar.set_loss_table(good, 0));
  AutoRange stuck;                                    // range above what a 1-entry table allows
  run_ranger(stuck, 90.0f, 100);
  CHECK(stuck.range() >= 1);
  const float one[1] = {0.0f};
  CHECK(!stuck.set_loss_table(one, 1));
  CHECK(stuck.range() >= 1);                          // hardware range not stranded
  const float nan_table[2] = {0.0f, std::nanf("")};
  CHECK(!ar.set_loss_table(nan_table, 2));
  const float inf_table[2] = {0.0f, INFINITY};
  CHECK(!ar.set_loss_table(inf_table, 2));
  CHECK(ar.max_level_db() == 29.0f + 55.0f);          // previous good table untouched
}
static void autorange_ignores_non_finite_rssi() {
  AutoRange ar;
  AutoRangeResult n = ar.update(std::nanf(""), 0);
  CHECK(!n.valid && !n.range_changed);
  AutoRangeResult i = ar.update(INFINITY, 20);
  CHECK(!i.valid && !i.range_changed);
  CHECK(ar.range() == 0);
  AutoRangeResult ok = ar.update(40.0f, 40);
  CHECK(ok.valid && ok.level_db == 40.0f);
}
static void autorange_does_not_chatter_at_window_edge() {
  AutoRange ar;
  int changes = 0;
  for (std::uint32_t t = 0; t < 8000; t += 20) {
    float raw = 56.0f - ar.attenuation_db();  // just above high_db at range 0
    if (ar.update(raw, t).range_changed) ++changes;
  }
  CHECK(changes == 1);  // one step up, then stable (41 dB is inside 20..55)
}
static void autorange_down_step_needs_sustained_weak_signal_in_time() {
  AutoRange ar;
  RangerRun up = run_ranger(ar, 90.0f, 100);
  std::uint8_t high = ar.range();
  CHECK(high >= 1);
  // A 1 s dip (shorter than dwell_down_ms = 1.5 s) must not remove attenuation.
  RangerRun dip = run_ranger(ar, 5.0f, 50, up.end_ms);  // 50 samples * 20 ms = 1 s
  CHECK(ar.range() == high);
  // Sustained weak signal does step down.
  run_ranger(ar, 5.0f, 1000, dip.end_ms + 2000);
  CHECK(ar.range() < high);
}
static void autorange_enforces_min_pause_between_changes() {
  AutoRange ar;
  std::uint32_t last_change = 0;
  bool have = false;
  for (std::uint32_t t = 0; t < 20000; t += 10) {
    float true_db = 200.0f;  // overload everywhere
    float raw = true_db - ar.attenuation_db();
    if (raw > 127.0f) raw = 127.0f;
    if (ar.update(raw, t).range_changed) {
      if (have) CHECK(t - last_change >= 300);
      have = true;
      last_change = t;
    }
  }
  CHECK(ar.range() == 5);
}
static void autorange_never_exceeds_limits() {
  AutoRange ar;
  RangerRun r = run_ranger(ar, 500.0f, 1000);
  CHECK(ar.range() == 5);
  run_ranger(ar, -50.0f, 3000, r.end_ms);
  CHECK(ar.range() == 0);
}
static void autorange_flags_over_range_and_caps_the_level() {
  AutoRange ar;
  run_ranger(ar, 500.0f, 1000);
  CHECK(ar.range() == 5);
  AutoRangeResult r = ar.update(65.0f, 100000);  // above the 55 dB window at max attenuation
  CHECK(r.over_range);
  CHECK(r.level_db == ar.max_level_db());
  AutoRangeResult ok = ar.update(40.0f, 100020);
  CHECK(!ok.over_range);
  CHECK(ok.level_db == 40.0f + 75.0f);
}
static void autorange_flags_floor_limited_readings() {
  AutoRange ar;
  RangerRun up = run_ranger(ar, 90.0f, 100);
  CHECK(ar.range() >= 1);
  // The signal vanishes: raw hits the receiver floor at high attenuation.
  RangerRun gone = run_ranger(ar, 0.0f, 50, up.end_ms);
  CHECK(gone.saw_floor_flag);
}

// ---------- Peak and tone ----------
static void peak_hold_keeps_max_then_decays() {
  PeakHold p(5000, 2.0f);
  CHECK(!p.has_peak());
  p.update(30, 0); p.update(80, 100); p.update(65, 200);
  CHECK(p.peak() == 80.0f);
  p.update(65, 4000);              // inside the hold window
  CHECK(p.peak() == 80.0f);
  p.update(65, 8100);              // 3 s past the hold at 2 dB/s: about 74
  CHECK(p.peak() < 80.0f && p.peak() > 70.0f);
  p.update(65, 14000);             // decayed below the reading: the new level wins
  CHECK(p.peak() == 65.0f);
  p.reset();
  CHECK(!p.has_peak());
  p.update(10, 20000);
  CHECK(p.peak() == 10.0f);
}
static void peak_default_decay_is_one_db_per_three_seconds() {
  PeakHold p;                       // 5 s hold, then 1 dB / 3 s (UX doc 2.4)
  p.update(80, 0);
  p.update(62, 5000 + 30000);       // 30 s past the hold: 10 dB lower, reading 18 dB below
  CHECK(std::fabs(p.peak() - 70.0f) < 0.2f);
}
static void peak_new_search_after_a_20_db_drop() {
  PeakHold p;
  p.update(80, 0);
  p.update(59, 1000);               // 21 dB below the peak: stale reference replaced
  CHECK(p.peak() == 59.0f);
}
static void pitch_is_monotonic_and_clamped() {
  float prev = level_to_pitch_hz(-20);
  CHECK(prev == 300.0f);
  for (float l = 0; l <= 120; l += 5) {
    float h = level_to_pitch_hz(l);
    CHECK(h >= prev);
    prev = h;
  }
  CHECK(level_to_pitch_hz(500) == 2000.0f);
}
static void pitch_still_discriminates_near_the_top_of_the_ranging_window() {
  AutoRange ar;
  float top = ar.max_level_db();
  CHECK(top == 130.0f);
  CHECK(level_to_pitch_hz(110.0f) < level_to_pitch_hz(125.0f));
  CHECK(level_to_pitch_hz(125.0f) < level_to_pitch_hz(top));
}

// ---------- Channel ----------
static void channel_commits_after_settle_time() {
  ChannelSelector c(30);
  CHECK(c.muted());
  CHECK(!c.update({true, false}, 0));
  CHECK(!c.update({true, false}, 20));
  CHECK(c.update({true, false}, 30));  // committed
  CHECK(c.channel() == Channel::Real);
  CHECK(!c.muted());
  CHECK(channel_khz(c.channel()) == 121500);
}
static void channel_switch_changes_and_reports_once() {
  ChannelSelector c(30);
  c.update({true, false}, 0);
  c.update({true, false}, 30);
  CHECK(c.channel() == Channel::Real);
  CHECK(c.update({false, true}, 100));  // leaving Real mutes at once
  CHECK(c.muted());
  CHECK(!c.update({false, true}, 120));  // still settling
  CHECK(c.muted());
  CHECK(c.update({false, true}, 130));
  CHECK(c.channel() == Channel::Exercise);
  CHECK(channel_khz(c.channel()) == 121375);
  CHECK(!c.update({false, true}, 200));  // no repeat report
}
static void channel_invalid_reading_mutes_immediately() {
  ChannelSelector c(30);
  c.update({true, false}, 0);
  c.update({true, false}, 30);
  CHECK(c.update({true, true}, 40));  // both contacts: fault
  CHECK(c.muted());
  CHECK(c.channel() == Channel::Unknown);
  c.update({false, false}, 50);       // neither: still unknown
  CHECK(c.muted());
}
static void channel_bounce_after_commit_never_leaves_old_channel_audible() {
  ChannelSelector c(30);
  c.update({true, false}, 0);
  c.update({true, false}, 30);
  CHECK(c.channel() == Channel::Real);
  // Contacts alternate between the two valid positions faster than settle_ms.
  for (std::uint32_t t = 110; t < 600; t += 10) {  // first reading departs from Real
    c.update(((t / 10) % 2) ? SwitchReading{false, true} : SwitchReading{true, false}, t);
    CHECK(c.muted());
  }
}
static void channel_bounce_does_not_commit() {
  ChannelSelector c(30);
  for (std::uint32_t t = 0; t < 200; t += 10)
    c.update(((t / 10) % 2) ? SwitchReading{true, false} : SwitchReading{false, true}, t);
  CHECK(c.muted());
}

// ---------- SweepLabeller ----------
// Sawtooth tone: falls from 1600 to 300 Hz over one period, then restarts.
static float saw(std::uint32_t t_ms, std::uint32_t period_ms) {
  float phase = float(t_ms % period_ms) / float(period_ms);
  return 1600.0f - 1300.0f * phase;
}
static SignalLabel run_sweep(SweepLabeller& s, std::uint32_t period_ms,
                             std::uint32_t t0, std::uint32_t t1) {
  SignalLabel last = SignalLabel::None;
  for (std::uint32_t t = t0; t < t1; t += 20) last = s.update(true, saw(t, period_ms), t);
  return last;
}
static void sweep_detected_at_three_per_second() {
  SweepLabeller s;
  CHECK(run_sweep(s, 333, 0, 3000) == SignalLabel::SweepTone);
}
static void plain_carrier_is_labelled_carrier_not_hidden() {
  SweepLabeller s;
  SignalLabel last = SignalLabel::None;
  for (std::uint32_t t = 0; t < 3000; t += 20) last = s.update(true, 0.0f, t);
  CHECK(last == SignalLabel::Carrier);  // still reported, never None
}
static void no_carrier_gives_none() {
  SweepLabeller s;
  CHECK(s.update(false, 1000.0f, 0) == SignalLabel::None);
}
static void sweep_label_decays_to_carrier_when_sweep_stops() {
  SweepLabeller s;
  run_sweep(s, 333, 0, 3000);
  SignalLabel last = SignalLabel::None;
  for (std::uint32_t t = 3000; t < 6000; t += 20) last = s.update(true, 0.0f, t);
  CHECK(last == SignalLabel::Carrier);
}
static void alternating_fixed_tones_are_not_a_sweep() {
  SweepLabeller s;  // 400 Hz / 1400 Hz, one cycle every 333 ms: no gradual descent
  for (std::uint32_t t = 0; t < 5000; t += 20) {
    float hz = ((t % 333) < 166) ? 1400.0f : 400.0f;
    CHECK(s.update(true, hz, t) != SignalLabel::SweepTone);
  }
}
static void long_continuous_sweep_never_drops_the_label() {
  SweepLabeller s;  // 600 ms period for 300 sweeps: the repeat counter must not wrap
  for (std::uint32_t t = 0; t < 180000; t += 20) {
    SignalLabel l = s.update(true, saw(t, 600), t);
    if (t >= 2000) CHECK(l == SignalLabel::SweepTone);
  }
}
static void alternating_period_train_is_not_confirmed() {
  SweepLabeller s;  // every sweep is individually valid, but periods alternate 200/600 ms
  std::uint32_t t = 0;
  for (int i = 0; i < 40; ++i) {
    std::uint32_t period = (i % 2) ? 600 : 200;
    for (std::uint32_t u = 0; u < period; u += 20, t += 20)
      CHECK(s.update(true, 1600.0f - 1300.0f * float(u) / float(period), t) != SignalLabel::SweepTone);
  }
}
static void too_fast_modulation_is_not_a_sweep() {
  SweepLabeller s;  // 160 ms period (6.25/s): ramp is gradual, so ONLY timing rejects it
  CHECK(run_sweep(s, 160, 0, 3000) != SignalLabel::SweepTone);
}
// Sweep k of a 280 ms train; sweep 2 carries a sustained +400 Hz reversal. Two
// periods (560 ms) still fit inside max_period_ms, so only chain-breaking, not
// the period check, can stop the restarts before and after the bad sweep from
// counting as consecutive.
static float train_with_one_bad_sweep(std::uint32_t t) {
  std::uint32_t k = t / 280;
  float hz = saw(t, 280);
  float phase = float(t % 280) / 280.0f;
  if (k == 2 && phase > 0.30f && phase < 0.60f) hz += 400.0f;
  return hz;
}
static void broken_chain_does_not_count_toward_confirmation() {
  SweepLabeller s;
  SignalLabel l = SignalLabel::None;
  std::uint32_t t = 0;
  // Restarts at ~280 and ~560 give one good period; the bad sweep 2 voids it.
  // Restarts at ~1120 and ~1400 then give only ONE good period since the break
  // (confirmation needs two), so there must be no SweepTone before ~1680.
  for (; t < 1500; t += 20) {
    l = s.update(true, train_with_one_bad_sweep(t), t);
    CHECK(l != SignalLabel::SweepTone);
  }
  for (; t < 2000; t += 20) l = s.update(true, train_with_one_bad_sweep(t), t);
  CHECK(l == SignalLabel::SweepTone);  // two consecutive clean periods confirm
}
// Stair-step ramp: six 200 Hz steps held about 55 ms each, one ramp per 333 ms.
static float stairs(std::uint32_t t) {
  std::uint32_t slot = (t % 333) / 55;  // 0..6
  if (slot > 5) slot = 5;
  return 1600.0f - 200.0f * float(slot);
}
static void staircase_ramp_confirms_when_uninterrupted() {
  SweepLabeller s;
  SignalLabel last = SignalLabel::None;
  for (std::uint32_t t = 0; t < 3000; t += 20) last = s.update(true, stairs(t), t);
  CHECK(last == SignalLabel::SweepTone);  // fixture is admissible on its own
}
static void tone_gaps_do_not_stitch_bursts_into_a_sweep() {
  SweepLabeller s;
  for (std::uint32_t t = 0; t < 6000; t += 20) {
    // Same stair steps, but one silent frame between every pair of bursts.
    bool gap = ((t % 333) % 55) < 20;
    CHECK(s.update(true, gap ? 0.0f : stairs(t), t) != SignalLabel::SweepTone);
  }
}
static void mid_ramp_reversal_is_rejected() {
  SweepLabeller s;
  SignalLabel last = SignalLabel::None;
  const float seq[] = {1600, 1300, 1000, 1500, 1200, 900};
  for (std::uint32_t k = 0; k < 120; ++k) last = s.update(true, seq[k % 6], k * 50);
  CHECK(last != SignalLabel::SweepTone);
}
static void cumulative_climb_in_small_steps_is_rejected() {
  SweepLabeller s;
  SignalLabel last = SignalLabel::None;
  std::uint32_t t = 0;
  for (int cycle = 0; cycle < 12; ++cycle) {
    for (float hz = 1600; hz >= 800; hz -= 100, t += 20) last = s.update(true, hz, t);
    for (float hz = 900; hz <= 1400; hz += 100, t += 20) last = s.update(true, hz, t);  // 100 Hz climbs
    for (float hz = 1300; hz >= 800; hz -= 100, t += 20) last = s.update(true, hz, t);
    CHECK(last != SignalLabel::SweepTone);
  }
}

int main() {
  RUN(filter_rejects_single_spike);
  RUN(filter_attacks_faster_than_it_releases);
  RUN(filter_response_in_seconds_does_not_depend_on_sample_rate);
  RUN(filter_reset_clears_the_stale_value);
  RUN(filter_spike_right_after_reset_does_not_seed_the_output);
  RUN(autorange_steps_up_on_strong_signal_and_compensates);
  RUN(autorange_uses_the_calibrated_loss_of_each_range);
  RUN(autorange_marks_samples_invalid_until_settled_at_any_rate);
  RUN(autorange_reset_from_nonzero_range_requests_hardware_and_settles);
  RUN(autorange_double_reset_keeps_the_settling_window);
  RUN(autorange_dropout_restarts_the_dwell);
  RUN(autorange_rejects_unusable_loss_tables);
  RUN(autorange_ignores_non_finite_rssi);
  RUN(autorange_does_not_chatter_at_window_edge);
  RUN(autorange_down_step_needs_sustained_weak_signal_in_time);
  RUN(autorange_enforces_min_pause_between_changes);
  RUN(autorange_never_exceeds_limits);
  RUN(autorange_flags_over_range_and_caps_the_level);
  RUN(autorange_flags_floor_limited_readings);
  RUN(peak_hold_keeps_max_then_decays);
  RUN(peak_default_decay_is_one_db_per_three_seconds);
  RUN(peak_new_search_after_a_20_db_drop);
  RUN(pitch_is_monotonic_and_clamped);
  RUN(pitch_still_discriminates_near_the_top_of_the_ranging_window);
  RUN(channel_commits_after_settle_time);
  RUN(channel_switch_changes_and_reports_once);
  RUN(channel_invalid_reading_mutes_immediately);
  RUN(channel_bounce_after_commit_never_leaves_old_channel_audible);
  RUN(channel_bounce_does_not_commit);
  RUN(sweep_detected_at_three_per_second);
  RUN(plain_carrier_is_labelled_carrier_not_hidden);
  RUN(no_carrier_gives_none);
  RUN(sweep_label_decays_to_carrier_when_sweep_stops);
  RUN(alternating_fixed_tones_are_not_a_sweep);
  RUN(long_continuous_sweep_never_drops_the_label);
  RUN(alternating_period_train_is_not_confirmed);
  RUN(too_fast_modulation_is_not_a_sweep);
  RUN(broken_chain_does_not_count_toward_confirmation);
  RUN(staircase_ramp_confirms_when_uninterrupted);
  RUN(tone_gaps_do_not_stitch_bursts_into_a_sweep);
  RUN(mid_ramp_reversal_is_rejected);
  RUN(cumulative_climb_in_small_steps_is_rejected);
  std::printf("\n%d tests, %d failed checks\n", g_run, g_failed);
  return g_failed ? 1 : 0;
}
