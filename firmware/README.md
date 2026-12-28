# YotasaweSniffer firmware

MIT licensed (see `../LICENSE`). Independent implementation: no code, text or layout from the VK3YNG Foxhunt Sniffer, and its name is not used (the name question is open with the owner). Only the concept and the public MK4 manual (starting antenna dimensions, cited in `../docs/reference-design.md`) were used. It is not a clean-room design.

## Layout
- `core/include/sniffer/`: portable, header-only C++17 logic. No heap, no exceptions, no hardware access.
  - `rssi_filter.h`: median-of-5 plus fast-attack/slow-release smoothing. `RssiFilter(sample_interval_ms, attack_tau_ms, release_tau_ms)` (defaults 20, 80, 600 ms).
  - `auto_range.h`: attenuator auto-ranging with hysteresis, reports a compensated level.
  - `peak_and_tone.h`: peak hold and level-to-pitch mapping.
  - `channel.h`: debounced 2-position channel switch (121.500 real / 121.375 exercise). The switch position is the state.
  - `sweep_label.h`: labels a signal sweep-tone or carrier. Label only, never mutes.
- `test/test_core.cpp`: host tests. Run `make test` here (needs only a C++17 compiler).

## Contracts the hardware driver must honour
- `AutoRange`, `PeakHold`, `ChannelSelector` and `SweepLabeller` take a monotonic millisecond clock (`now_ms`) on each call, so their timing in milliseconds does not depend on the RSSI sampling rate.
- `RssiFilter` takes no clock. `update()` takes only the sample. The sample interval and the attack and release time constants are given once to the constructor, and the filter coefficients are computed from them. Its response in seconds therefore matches the time constants only if the driver calls `update()` at that fixed interval, so construct it with the real RSSI sampling interval.
- `AutoRange::update()` returns `valid == false` for samples taken while the attenuator settles, for non-finite RSSI, and flags `over_range` and `floor_limited` levels. Only valid samples may feed the peak, the tone or the display.
- When `range_changed` (or `reset()` returns true) the driver selects hardware step `range()`. `attenuation_db()` is the MEASURED loss of that step, used for compensation only. Install per-unit, per-channel measurements with `set_loss_table()`, which rejects bad tables.
- `ChannelSelector` needs both throws of an SPDT switch wired to separate inputs, so an open wire reads as Unknown.
- On every channel commit (including to Unknown): mute, `AutoRange::reset(now)`, `RssiFilter::reset()`, `PeakHold::reset()`, `SweepLabeller::reset()`.
- `PeakHold` does not implement the no-signal timeout or the reset on an attenuator step; the caller resets it for those.

## Quick start with the helper script (Linux or macOS, no Arduino IDE needed)
`./sniffer.sh` wraps the ESP-IDF commands below, so there is one codebase and one build system. On a new machine:
```
cd firmware
./sniffer.sh doctor      # what is missing? (prints the apt/dnf/pacman line to install)
./sniffer.sh setup       # once: clones ESP-IDF v5.5.7 into ~/esp/esp-idf and installs the ESP32-C6 toolchain
./sniffer.sh run         # build, flash the board over its USB-C port, then show its serial log
```
`build`, `flash`, `monitor` and `clean` run separately; `flash` and `monitor` take a port argument if more than one is found. On Linux the user must be in the `dialout` group (`uucp` on Arch): `sudo usermod -aG dialout $USER`, then log out and in. Untested so far: `setup` on a machine without ESP-IDF, and anything on a machine other than the owner's Mac.

## ESP-IDF bring-up project (`esp32c6-bringup/`)
Targets the owner's Waveshare ESP32-C6-LCD-1.3 dev board (pin map in `../docs/dev-board-waveshare-esp32-c6-lcd-1.3.md`). It uses the portable core through the header-only component `components/sniffer_core` and exercises the ST7789 display
(channel banner, live bar, peak tick), the ADC, an LEDC tone, the channel switch through `ChannelSelector`, an I2C scan and the BOOT button. **It compiles with ESP-IDF v5.5.7 (about 220 KB image) and was flashed to the owner's board on 2026-12-27: it boots (chip v0.2, 4 MB flash, 160 MHz), runs the loop and reads the ADC with no errors or warnings except an empty I2C scan. The display, tone and channel switch have not been confirmed by eye or ear.** To build:
```
export IDF_TOOLS_PATH="$HOME/git/jmagnin/source/.espressif"; . ~/git/jmagnin/source/esp-idf/export.sh
cd firmware/esp32c6-bringup && idf.py set-target esp32c6 && idf.py build
```
To flash the owner's board over its own USB-C port (it appears as `/dev/cu.usbmodem101`; if it does not enter download mode, hold BOOT and tap RST): `idf.py -p /dev/cu.usbmodem101 flash monitor`. **Flashing overwrites what is on the board, so it needs the owner's go-ahead.** With nothing wired, both channel-switch inputs float high and the banner shows the grey UNKNOWN state; briefly jumper GPIO17 (REAL) or GPIO3 (EXERCISE) to GND to see the solid or hatched banner.

**Mock data is the default** (`kMockData = true` in `main.cpp`): the bar, peak tick and tone follow a 40 s simulated search, ignoring GPIO1, and a small magenta square at the bottom right of the screen marks mock mode. Set it to `false` to use the ADC test pin instead. With mock data off, the RSSI level is a stand-in (millivolts / 24 mV per dB). The dev board exposes only about 7 free GPIOs, so the attenuator, LNA bypass and amplifier shutdown are not exercised.

## Status
The portable core and its 42 host tests are done. The ESP-IDF bring-up project builds and runs on the dev board. **Unmeasured defaults:** the auto-range window (20 to 55 dB raw) needs the receiver bench test (`../docs/bench-plan.md`, A1), and the sweep parameters come from a secondary source and must be tuned on real recordings (C1, C2). Not written yet: the Si4732, audio, attenuator and product-display drivers. The receiver (R1 with the Si4732) is untested (`../docs/receiver.md`); the MCU is the ESP32-C6 on ESP-IDF v5.5.7 (`../docs/esp32c6-evaluation.md`).

The screen shows the banner (`121.5` orange for REAL, `121.375` green hatched for EXERCISE), the bar graph with its peak tick, and the attenuator step (0 to 5) as one big digit in a column to the right of the bar. In mock mode the step comes from `AutoRange` running on a simulated attenuator.
