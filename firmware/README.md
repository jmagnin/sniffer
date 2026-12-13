# YotasaweSniffer firmware

MIT licensed (see `../LICENSE`). Clean-room design: no code, text or layout from the VK3YNG Foxhunt Sniffer.

## Layout
- `core/include/sniffer/`: portable, header-only C++17 logic. No heap, no exceptions, no hardware access.
  - `rssi_filter.h`: median-of-5 plus fast-attack/slow-release smoothing.
  - `auto_range.h`: attenuator auto-ranging with hysteresis, reports a compensated level.
  - `peak_and_tone.h`: peak hold and level-to-pitch mapping.
  - `channel.h`: debounced 2-position channel switch (121.500 real / 121.375 exercise). The switch position is the state.
  - `sweep_label.h`: labels a signal sweep-tone or carrier. Label only, never mutes.
## Contracts the hardware driver must honour
- Timing is in milliseconds and independent of the RSSI sampling rate. Pass a monotonic millisecond clock.
- `AutoRange::update()` returns `valid == false` for samples taken while the attenuator settles, for non-finite RSSI, and flags `over_range` and `floor_limited` levels. Only valid samples may feed the peak, the tone or the display.
- When `range_changed` (or `reset()` returns true) the driver selects hardware step `range()`. `attenuation_db()` is the MEASURED loss of that step, used for compensation only. Install per-unit, per-channel measurements with `set_loss_table()`, which rejects bad tables.
- `ChannelSelector` needs both throws of an SPDT switch wired to separate inputs, so an open wire reads as Unknown.
- On every channel commit (including to Unknown): mute, `AutoRange::reset(now)`, `RssiFilter::reset()`, `PeakHold::reset()`, `SweepLabeller::reset()`.
- `PeakHold` does not implement the no-signal timeout or the reset on an attenuator step; the caller resets it for those.

- `test/test_core.cpp`: host tests. Run `make test` here (needs only a C++17 compiler).

## Status
Core logic only. **Placeholder values**: the auto-range window (20 to 55 dB raw) and the sweep parameters
are not measured. The first needs the receiver bench test (docs/architecture.md, risk 1). The second comes
from a secondary source and must be tuned on real recordings. Hardware drivers (Si4732, display, audio,
attenuator, MCU HAL) and the PlatformIO project are not written yet, because the MCU and receiver are not final.
