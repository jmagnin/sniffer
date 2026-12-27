# Firmware and UX

Current design only. Nothing here is bench-measured. The code in `../firmware/core/include/sniffer/*.h` and the 42 host tests in `../firmware/test/test_core.cpp` are the truth for the signal-processing API; where this document says "proposal, not in code" the item is a design intent that no code implements yet.

Legend: **[V]** read in a source (URL given); **[U]** unverified (judgment, owner statement or a source not retrieved); **[A]** arithmetic or assumption, to be replaced by a measurement.

## 1. Scope and principles
- Two channels only: **121.500 MHz = REAL** (SATER search) and **121.375 MHz = EXERCISE**. They are 125 kHz apart (arithmetic). 121.375 MHz as an exercise frequency and its signal being the same swept AM tone as a real ELT are owner statements, with no published source found **[U]**. One sweep-detector parameter set therefore serves both channels; only the RSSI calibration is per channel.
- Receive only. Runtime requirement: 4-5 h of consecutive sniffing (`power-budget.md`).
- Simplicity rule: do not over-complexify. No menus in the field, no scanning, no touchscreen.
- Principles: eyes-free first (everything essential is also audible); glove and rain proof (physical controls only); never mistake exercise for real (the channel is always visible, audible and tactile); fail safe (the sweep detector adds confidence and never hides a carrier); monotonic feedback (moving toward the source always raises the displayed level, whatever the attenuator did).

## 2. Controls
**Channel switch.** A detented 2-position SPDT switch (candidate Knitter MTE 106 D, backup E-Switch 200AWMSP1T1A1M2QE; ratings in `bom.md`), recessed or guarded so it cannot be flipped in a pocket, marked on the case with shape as well as colour:

| Position | Label | Case marking |
|---|---|---|
| A | `REEL / REAL  121.500` | **orange**, solid |
| B | `EXERCICE / EXERCISE  121.375` | **green**, hatched (the hatching keeps the channel readable without colour) |

The switch position is the state: nothing is stored, so after a battery swap the channel cannot disagree with the switch. Both throws go to separate MCU inputs, so an open wire reads Unknown rather than a valid position (`ChannelSelector`, `channel.h`).

**Buttons** (no menus, MEC 3FTH9 under a printed boot, IP claim unverified). The assignments below are the design intent; **proposal, not in code** except where noted:

| Button | Short press | Long press |
|---|---|---|
| POWER | Night mode on/off | Hold 1 s: on; hold 2 s: off, with an on-screen countdown |
| AUDIO | Volume step: off / low / medium / high (the visual stays active) | Toggle *tone* (pitch follows level) / *raw* (demodulated audio) |
| MARK | Log a mark (level, attenuation, time, channel) with a confirmation beep | Reset peak hold and re-arm auto-ranging |

In the bring-up project the board's BOOT button (GPIO9) stands in for MARK and a short press resets the peak hold only (it does not re-range). Setup (language, calibration entry; proposal) is entered by holding POWER + MARK while powering on; the channel is never changed from setup, only by the switch. Auto power-off after inactivity is not decided. Marks have no storage or export path yet.

## 3. Display
Product display: a **colour TFT** (owner decision; the dev board's 1.3 in IPS ST7789V2 240 x 240 is the reference, the product panel is being chosen; see `bom.md`). Sunlight readability and cold behaviour are bench tests.

Single screen, landscape, no paging. The top band is the **persistent channel banner** (owner: it shows the frequency, `121.5` for a real search and `121.375` for an exercise): always drawn, never blanked, never covered, present in every mode including night mode.

```
REAL (switch A)                              EXERCISE (switch B)
+----------------------------------------+   +----------------------------------------+
|#### REEL / REAL   121.500 #############|   |//// EXERCICE / EXERCISE  121.375 ///////|
| [ELT]  ATT 30 dB             [BAT ###.]|   | [EXO]  ATT 30 dB             [BAT ###.]|
| [########################|.......] pk  |   | [########################|.......] pk  |
|  PLUS CHAUD / WARMER (arrow)     M:07  |   |  PLUS CHAUD / WARMER (arrow)     M:07  |
+----------------------------------------+   +----------------------------------------+
 solid band, solid bar outline                hatched band, dashed bar outline, "EX" mark
```

Banner rules (design intent; the banner, its two styles and the Unknown state exist in the bring-up project, the rest is **proposal, not in code**):
1. **Colours (owner): orange banner for a real search, green for an exercise.** The channel is also carried by shape and text, so it never depends on colour alone (orange and green can be confused with some colour vision, and a monochrome or sunlit display loses colour): solid versus hatched band, `ELT` versus `EXO`, solid versus dashed bar outline.
2. In night mode the banner stays at minimum but non-zero contrast. Blanking of the content area (interval undecided; 10 s used as a placeholder) never applies to the banner. Audio continues while the content is blanked.
3. While the switch reads Unknown (both or neither contact closed, or not yet stable) the banner shows `CANAL ?` (grey in the bring-up project) and the receiver is muted.
4. Status icon: `ELT` (REAL) or `EXO` (EXERCISE) when `SweepLabeller` returns `SweepTone`; `PORTEUSE / CARRIER` for `Carrier`; blank for `None`.
5. EXERCISE never uses the real-alert styling: the close-range banner reads `EXERCICE - TRES PRES`.

Other elements (**proposal, not in code**): bar graph of the compensated level with a peak tick (the bring-up draws a bar and a tick from a stand-in level); a warmer/colder trend over about 5 s with 1-2 dB hysteresis and an arrow, so it works without reading; `TRES PRES / VERY CLOSE` when `AutoRange` reports `over_range` (maximum attenuation and still above the window) and the level is high; a 4-segment battery icon with a blinking `BAT FAIBLE / LOW BAT` at the warning threshold (section 8). Use a font with accented glyphs.

Bilingual labels (compact, icon first; both languages where space allows, otherwise chosen in setup):

| EN | FR | EN | FR |
|---|---|---|---|
| ELT BEACON | BALISE ELT | NIGHT | NUIT |
| CARRIER | PORTEUSE | LOW BATTERY | BATTERIE FAIBLE |
| PEAK | PIC | OFF | ARRET |
| ATTENUATION | ATTENUATION | REAL | REEL |
| WARMER / COLDER | PLUS CHAUD / PLUS FROID | EXERCISE | EXERCICE |
| VERY CLOSE | TRES PRES | CHANNEL | CANAL |
| MARK / RESET | MARQUER / RAZ | | |

## 4. Channel behaviour and audio cues
The firmware always tunes to whatever the switch says and says so.

**As implemented** (`ChannelSelector`, default settle 30 ms): any departure from a committed position mutes at once (the channel becomes Unknown and `update()` returns true); the new position must then be stable for 30 ms before it is committed, so a bouncing switch can never leave the old channel audible. Both contacts closed, or neither, is Unknown. `update()` returns true on every commit, including the change to Unknown. On every true return the caller must: mute, `AutoRange::reset(now)` (move the attenuator hardware to range 0 if it returns true), `RssiFilter::reset()`, `PeakHold::reset()`, `SweepLabeller::reset()`; **retune the receiver and play the channel cue only when `channel()` is Real or Exercise** (`channel_khz(Unknown)` is 0, so there is no valid tuning target while Unknown). The bring-up loop resets the filter, the peak and `AutoRange`, mutes the tone, and redraws the banner (it does not use `SweepLabeller`; `AutoRange` runs on a simulated attenuator in mock mode, which is the default, and is not used in ADC mode, where the displayed step stays 0). If the per-channel loss tables differ, `set_loss_table()` is called again on the change (section 6).

**Proposal, not in code:**
1. At power-on read the switch, tune, show a full-screen channel splash for 2 s, then play the channel cue. On a switch change show the splash for 1.5 s. A button press may skip the splash.
2. Retune: the channel change is a 125 kHz retune of the Si4732 behind a fixed 100 MHz LO. Its settling time is **unmeasured** (`bench-plan.md`, A series); the content stays blank for that time.
3. Cues, independent of the volume setting except "off", with a minimum volume floor: REAL one long low steady note (about 1 s); EXERCISE three short high beeps (about 100 ms each). Pitches and durations are untested and must differ clearly for people with hearing loss and in wind.
4. EXERCISE search tone is pulsed instead of continuous, and a short double-chirp reminder plays every 30 s (none in REAL). Untested.
5. Marks carry the channel (`REAL` or `EXO`) so exercise marks cannot be mistaken for real ones.
6. No automatic channel scanning. A beacon on the other channel is not detected, by design.

## 5. Field workflow
| Phase | The user | The device |
|---|---|---|
| 0. Power on | Set the switch first, then hold POWER | Splash and cue (section 4), version, battery, language |
| 1. Detect | Stands still, slow 360 degree turn | Audio audible; `ELT`/`EXO` once the sweep is confirmed, else `PORTEUSE` |
| 2. Coarse bearing | Sweeps slowly, stops at the maximum, presses MARK | Bar, peak hold, pitch rise |
| 3. Approach | Walks along the bearing, re-checks every 100-200 m | Auto-ranging keeps the bar mid-scale; `ATT` rises as the source nears |
| 4. Close in (about 100 m to 10 m) | Sweeps again, uses body shadowing | Maximum attenuation; the peak is kept in compensated dB, so an attenuator step does not reset it |
| 5. Localise | Reduces the search radius, presses MARK at the maximum | `TRES PRES` when the front end is at its least sensitive setting and the level is still high |

## 6. Signal processing as implemented
All state is in dB. Everything is `float`; there is no heap and no exceptions. The ESP32-C6 has no FPU, so `float` and `std::exp` run in software, unmeasured on the target (`esp32c6-evaluation.md`).

Intended wiring (the core does not enforce the order; the bring-up project uses `RssiFilter`, `PeakHold`, `ChannelSelector` and `level_to_pitch_hz`, plus `AutoRange` on a simulated attenuator in mock mode only, with the ADC reading as a stand-in level at 24 mV/dB):

```
raw RSSI (dB) -> AutoRange.update -> valid? -> RssiFilter -> bar, PeakHold, level_to_pitch_hz
                  (compensates by the measured loss of the range the sample was taken at)
```

### RssiFilter (`rssi_filter.h`)
Median of 5 (removes single-sample spikes; delay about two samples) followed by a one-pole filter with fast attack and slow release. Coefficients are `1 - exp(-dt/tau)` from the sample interval and the time constants, so the response in seconds is independent of the sampling rate **only if `update()` is called at that fixed interval**. Constructor defaults: interval 20 ms, attack tau 80 ms, release tau 600 ms; the bring-up loop constructs it with its real 50 ms period. `has_value()` is false until three samples have arrived after construction or `reset()`, so one spike right after a reset cannot seed the output. A second instance with a 30 ms attack for the pitch path is suggested in the header (proposal, not in code). Delay estimate **[A]**: an 80 ms attack lag at a 90 degree/s sweep puts the apparent peak about 7 degrees behind the true pointing, plus the median delay; the sweep rate is an assumption.

### AutoRange (`auto_range.h`)
Picks one of up to 8 attenuator steps (`kMaxRanges`) so the raw RSSI stays inside a window, and reports a **compensated level** `raw + attenuation of the range the sample was taken at`, so the bar and the tone are continuous across steps. Defaults are **placeholders** until the RSSI window is measured under the receiver's AGC (`bench-plan.md`):

| Parameter | Default | Meaning |
|---|---|---|
| `low_db` / `high_db` | 20 / 55 | window of trustworthy raw RSSI |
| `floor_db` | 0 | raw at or below this carries no level information |
| `step_db` | 15 | nominal attenuation per step |
| `max_range` | 5 | 6 steps, 0..75 dB nominal |
| `dwell_up_ms` | 60 | overload must persist this long before a step up |
| `dwell_down_ms` | 1500 | weak signal must persist this long before a step down |
| `settle_ms` | 100 | samples this soon after a change are flagged invalid |
| `min_pause_ms` | 300 | no change sooner than this after the last (at least `settle_ms`) |
| `hysteresis_margin_db` | 5 | spare room every measured step must leave inside the window |

Behaviour:
- **Result flags.** `valid` is false within `settle_ms` of a change, whatever the sampling interval, and for a non-finite sample; only valid samples may feed the filter, the peak, the tone or the display. `range_changed` means the driver must select hardware step `range()` (the nominal step); `attenuation_db()` is the measured loss and is used only for compensation. `over_range`: at the top range and raw above `high_db`; the level is a floor and is capped at `max_level_db()` (`loss[top] + high_db`, 130 dB with the defaults). `floor_limited`: at a non-zero range with raw at or below `floor_db`; the level is an upper bound.
- **Timing.** Steps up are fast (60 ms dwell) to avoid overload, steps down slow (1500 ms dwell). A non-finite sample restarts both dwells without touching the range or the settling timers.
- **No chatter.** The 35 dB window against a 15 dB nominal step plus the 5 dB margin means one step cannot immediately trigger the opposite step (tests `autorange_does_not_chatter_at_window_edge`, `autorange_enforces_min_pause_between_changes`).
- **Measured loss tables.** `set_loss_table(loss_db, n)` installs the per-unit, per-channel measured insertion loss. It returns false and leaves the previous table untouched for: a null or empty table, more than 8 entries, a non-finite entry, a first entry below 0, a decreasing table, a step of `high_db - low_db - hysteresis_margin_db` (30 dB with the defaults) or more, or a current range beyond the new table. Call `reset()` afterwards. The test fixture `{0, 14, 29, 43, 58, 72}` is an invented example of "not 15 dB steps", **not a measurement**; with it the compensated level stays continuous (error below 0.01 dB), while the nominal 15 dB table gives an error of at least 1 dB.
- **`reset(now_ms)`** returns to range 0 (MARK long press, channel change). It returns true when the hardware must move, and then settling starts exactly as for a normal change; a reset at range 0 changes nothing and keeps any settling window still running, so the two resets of a channel switch cannot cut it short.

### PeakHold (`peak_and_tone.h`)
Holds the maximum compensated level for 5 s, then decays about 1 dB per 3 s. A reading 20 dB or more below the peak starts a new search and replaces it. Because the peak is stored in compensated dB, an attenuator step does not invalidate it. **Not in the class, caller's job:** `reset()` on MARK long press and on a channel change, and the roughly 30 s without signal reset (proposal, not in code).

### Pitch mapping
`level_to_pitch_hz` maps a compensated level of 0 to 130 dB linearly to 300-2000 Hz, clamped. `max_db` must cover `AutoRange::max_level_db()` or strong signals share one pitch. The ESP32-C6 has no DAC: the tone is an LEDC square wave, with an RC filter before the audio amplifier (bring-up: GPIO16). Open: the IP67 speaker candidate responds from about 680 Hz **[U, from `architecture.md`]**, so the low end of this range and of the ELT sweep may be inaudible; a bench listen decides.

### SweepLabeller (`sweep_label.h`): label only, never mutes
Labels a signal `None`, `Carrier` or `SweepTone`. It **never mutes, gates or hides** a carrier: the sweep figures are unverified, so a beacon whose sweep deviates from the assumed window must still appear in the bar and tone as `Carrier`.

Input per audio frame (every 50 ms or faster): a carrier-present flag from the RSSI and a tone-frequency estimate in Hz (0 when none). **The core contains no tone estimator and the design does not yet say how audio reaches the MCU** (open item). Behaviour, with the `SweepConfig` defaults:
- No carrier: reset and `None`.
- A sweep is a gradual descent of at least 500 Hz (`min_drop_hz`) with no frame-to-frame fall above 300 Hz (`max_down_step_hz`) and no rise above 100 Hz over the running minimum (`max_up_jitter_hz`), ended by an upward jump above 600 Hz (`restart_jump_hz`). Two tones alternating abruptly do not qualify.
- Restarts must recur every 200-600 ms (`min_period_ms`, `max_period_ms`), each period within 20 % of the previous one (`period_tolerance`). `SweepTone` is confirmed after 2 consecutive consistent periods (`sweeps_to_confirm`). A broken chain, a tone gap or an out-of-range period voids the evidence.
- A confirmed label persists through gaps and falls back to `Carrier` 1500 ms after the last confirmation (`lost_after_ms`).
- Arithmetic **[A]**: a 1600 to 300 Hz sweep at 4 per second sampled every 50 ms falls 260 Hz per frame, close to the 300 Hz step limit; 20 ms frames leave ample margin.

What the target signal is **[V, secondary only]**: an AM carrier with an audio tone swept downward from 1600 to 300 Hz, 2-4 sweeps per second (https://en.wikipedia.org/wiki/Emergency_locator_transmitter, which cites ISED RSS-287 and an EBC-502HM spec sheet that were not read). ICAO Annex 10 Vol. V keeps 121.5 MHz on ELTs "to allow homing" **[V]** (https://www.skybrary.aero/articles/emergency-locator-transmitter-elt); satellites stopped processing 121.5 MHz alerts in 2009 so it is homing-only **[V]** (https://en.wikipedia.org/wiki/Cospas-Sarsat). The primary specifications (Annex 10 Vol. V ch. 2, TSO-C91a, ED-62, RTCA DO-183) were not retrieved, so the sweep span, rate, modulation factor and duty cycle are unverified. Wikipedia and Skybrary were read in the earlier research session and not re-read for this document.

**Proposal, not in code, for the tone estimator** **[A]**: sample demodulated audio at 8 kHz, remove DC, run a Goertzel bank of about 24 bins over 300-1600 Hz on a 25 ms window every 10 ms (about 0.5 million multiply-adds per second, software float on the C6, unmeasured), take the strongest bin per frame if it is sufficiently above the bin median, and feed that frequency to `SweepLabeller`. Do not drive the bar from audio level: use RSSI, because audio level depends on modulation depth. Thresholds must be tuned on real recordings of a real ELT and an exercise beacon; recordings on 121.500 MHz are taken off air or through a cable, never by transmitting on 121.500 MHz.

## 7. Calibration, per unit and per channel
Per-channel because the two channels are 125 kHz apart and the front-end filters, mixer spurs and detector slope may differ; if the two tables agree within about 1 dB on all units a table plus an offset may replace the doubled work **[U]**. Needs a 121.5 MHz source with calibrated output and, ideally, a step attenuator. Proposal, about 10 minutes per unit **[A]**:
1. **RSSI curve:** inject an AM carrier (30 % at 1 kHz) from about -110 to -20 dBm in 10 dB steps with the attenuator at 0. **R1 (primary): record the Si4732 RSSI read over I2C against the injected level** and store a piecewise-linear table of reported RSSI to dB (the Si4732 AGC limits the usable window; see `receiver.md`). **R3m only: the detector output reaches an ESP32-C6 ADC pin, so store raw ADC code to dB**; the ADC's calibrated error is up to +-40 mV at the 3.3 V range, about +-1.7 dB at a 24 mV/dB slope (calculation). Levels depend on the front end.
2. **Attenuator steps:** at a fixed level switch every step and record the insertion loss; load it with `set_loss_table()`.
3. **Noise floor** with a 50 ohm termination (sets the carrier-detected threshold; birdies may sit on one channel only).
4. **Audio level** at a known modulation depth.
5. **LO offset:** the 100 MHz oscillator is not trimmed (+-20 ppm, 2 kHz); measure the offset once per unit (`receiver.md`).
6. **Battery ADC:** one point against a multimeter.
7. **Switch check:** both positions read correctly, banner and cue correct.
8. Store the tables with a CRC and the unit serial in a flash area that survives a firmware update, and print a label.

Without a calibrated source, calibrate against a golden unit in a shielded box: absolute dB is then uncertain, which does not affect the bearing. 121.5 MHz is the international distress frequency; never transmit on it over the air for tests, use a shielded box or conducted injection **[U, established practice, not cited]**, and confirm with the competent authority how exercise transmissions on 121.375 MHz are authorised **[U]**.

## 8. Battery behaviour (Li-ion, `battery-liion.md`)
One protected 18650 charged at home in an external charger; no on-board charger, gauge or temperature-inhibit circuit. Cell: Jauch LI18650JLS HB 3.35AH PROTECTED. The cell's own protection cuts at 2.50 V +-0.10 (release 2.90 V +-0.10), while the TPS63900 buck-boost keeps regulating down to about 1.65 V falling UVLO, so without firmware action the unit would die abruptly at the cell's cut-off.
- **Measurement:** 2 x 470 kOhm divider with 100 nF to an ADC1 pin: about 2.1 V at 4.2 V and about 4.5 uA drain (arithmetic). The ESP32-C6 ADC source-impedance limit with that divider (about 235 kOhm Thevenin) has not been read: bench-check the divider and the ADC calibration (`battery-liion.md`).
- **Thresholds, proposals to tune:** warn at about 3.5 V (`BAT FAIBLE / LOW BAT`), shut down at about 3.0 V. Require several consecutive low readings, add hysteresis, and judge them under load: Li-ion voltage is a rough gauge and sags with load and cold. Record a discharge curve at 20 C and at 0 C with the real load before fixing the numbers.
- **Shutdown action:** mute, show the message, then power down. Whether firmware can fully disconnect the converter depends on the TPS63900 output state with EN low, which is an open bench test (the backup TPS63802 has a documented load disconnect).
- No cell: the unit does not run (VBUS is not connected, section 9).

## 9. Firmware architecture
- **Toolchain:** ESP-IDF v5.5.7, C++17. Prototype board: Waveshare ESP32-C6-LCD-1.3 (`dev-board-waveshare-esp32-c6-lcd-1.3.md`); batch module ESP32-C6-MINI-1-N4 or -H4 (`esp32c6-evaluation.md`).
- **`firmware/core/include/sniffer/`:** portable header-only C++17 logic (`RssiFilter`, `AutoRange`, `PeakHold`, `level_to_pitch_hz`, `ChannelSelector`, `SweepLabeller`). No hardware access, no heap. Time-dependent classes take a monotonic millisecond clock on each call; `RssiFilter` takes none. Host tests: `make -C firmware test` (42 tests, built with `-Wall -Wextra -Wpedantic -Werror` and AddressSanitizer plus UBSan).
- **`firmware/components/sniffer_core`:** the ESP-IDF component that exposes the headers.
- **`firmware/esp32c6-bringup`:** an ESP-IDF project for the dev board. It builds with v5.5.7 (about 220 KB image) and was flashed to the owner's board on 2026-12-27: it boots (chip v0.2, 4 MB flash, 160 MHz), runs the loop and reads the ADC without errors. **The display, the tone and the channel switch have not been confirmed by eye or ear.** It shows the banner (solid orange with `121.5` for REAL, hatched green with `121.375` for EXERCISE, grey Unknown), a bar and a peak tick with the attenuator step as one big integer in its own column to the right of the bar (0 = maximum sensitivity, as on the VK3YNG sniffer; in mock mode `AutoRange` runs on a simulated attenuator), drives an LEDC tone, reads the switch through `ChannelSelector`, scans I2C (empty) and uses BOOT as MARK. Loop period 50 ms. The detector is not connected, so the level is a stand-in. Build and flash commands are in `../firmware/README.md`.
- **Radio never started:** `CONFIG_BT_ENABLED=n` and `CONFIG_IEEE802154_ENABLED=n`; `CONFIG_ESP_WIFI_ENABLED` cannot be switched off from `sdkconfig.defaults` in v5.5.7, so the project CMake uses `MINIMAL_BUILD` and no Wi-Fi, networking or PHY component is linked (verified by building). The 40 MHz crystal and PLLs still run; their 3rd harmonic (120 MHz) is 1.5 MHz below the 121.5 MHz channel (arithmetic, unmeasured).
- **Not written yet:** the Si4732 driver (I2C), the attenuator, LNA-bypass and amplifier-shutdown drivers, the audio path to the MCU, the production display driver, the UX state machine, and the calibration store. Target structure (proposal): an application layer (loop, UX state machine, screens, FR/EN string table) over `core/`, with the hardware behind small interfaces and a host fake for tests.
- **Tests to add (proposal):** replay of recorded RSSI and audio traces; a closed-loop model of attenuator, detector and AGC against an approaching source to prove bounded switches and a monotone compensated level; golden-file rendering of the screen in both channels and night mode (property: no frame lacks the banner); channel-switch tests (a switch mid-signal resets all state, a bouncing switch mutes and shows `CANAL ?`).
- **Unit updates:** a wired flash over the USB port under the battery door, `idf.py flash`, then verify the version shown at boot; a `flash_all` script is a proposal. No Wi-Fi or over-the-air update.

### USB recovery rules (`usb-port.md`)
- The port is a USB-C receptacle inside the battery compartment, data only, to the native USB-Serial/JTAG (GPIO12 = D-, GPIO13 = D+); VBUS is not connected, so the cell must be inserted and the chip powered to enumerate (whether POWER gates the converter during flashing is an open decision). Enumeration with VBUS unwired is an inference, to confirm on the bench.
- **Firmware must not** disable the USB-Serial/JTAG peripheral, reconfigure GPIO12 or GPIO13, or enter deep sleep, and light sleep can leave the host unable to re-enumerate: the device then disappears from the host.
- **Recovery:** hold GPIO9 (BOOT) low and reset; GPIO8 must be high (GPIO8 = GPIO9 = 0 is invalid). The production board provides a BOOT pad on GPIO9 and a reset path reachable from the battery compartment, with no large capacitor on GPIO9. This is why the dev board's use of BOOT as MARK is a prototype convenience only.
- esptool needs `--after watchdog-reset` to leave download mode. Prototype: if the board does not enter download mode, hold BOOT and tap RST; flashing overwrites the board and needs the owner's go-ahead.

## 10. Bearing accuracy: error sources and what firmware does
Wavelength at 121.5 MHz is 299.79 / 121.5 = 2.47 m (computed), so the body, hands and vehicles are within a wavelength of the antenna. Field accuracy is **not measured**: +-10-20 degrees is our estimate for a handheld Yagi **[U]**; "overall bearing accuracies of 2 to 10 deg (rms)" is reported for professional amplitude-comparison systems, not handhelds **[V]** (https://en.wikipedia.org/wiki/Radio_direction_finding). The pass criterion and protocol are not agreed (`bench-plan.md`, owner decision); 20 bearings per unit on a test range with mean, rms and 95th percentile is a proposal.

| Error source | Effect | What helps |
|---|---|---|
| Wide beamwidth, flat peak | Peak position uncertain by tens of degrees **[U]** | Slow sweeps, a Yagi, a second position; firmware shows the peak tick and the pitch |
| Filter lag during a sweep | Apparent peak behind the true bearing (about 7 degrees at 90 degree/s, section 6) | Short attack time constant, "sweep slowly" hint |
| RSSI quantisation and noise | Peak jitter | Median of 5 plus the one-pole filter; averaging several sweeps |
| AGC pumping by the 2-4 Hz sweep (hardware dependent) | Ripple on RSSI, false peaks | Release tau of 600 ms smooths it; ask the receiver bench (`bench-plan.md`) |
| Attenuator switching glitches and step error | Jump in the displayed level | `valid` blanking after a step, per-unit loss table, hysteresis |
| Front-end overload at close range | Compression, a flat or smeared peak | Auto-ranging keeps the front end in its window; `over_range` flag |
| Multipath, terrain reflections, wreckage re-radiation | Wrong bearing or several peaks | Marks from more than one position; no firmware fix |
| Polarisation mismatch | Level changes with antenna orientation | Rotate the antenna for maximum; no firmware fix |
| Operator body effects | Pattern shift | Same posture for every mark; no firmware fix |

## 11. Open items
- Primary ELT modulation specifications (Annex 10 Vol. V, TSO-C91a, ED-62) not read; a recording of an exercise beacon on 121.375 MHz to confirm it matches the swept tone (owner states it does).
- How demodulated audio reaches the MCU, and the tone estimator that feeds `SweepLabeller`.
- Si4732 retune and settling time between channels, RSSI window and AGC behaviour at 2-4 Hz, attenuator step values, LO offset (`bench-plan.md`, `receiver.md`); until then the `AutoRange` defaults are placeholders.
- Speaker choice and low-frequency response against the 300 Hz sweep end; the pitch range follows.
- Production colour TFT panel, its readability in sun and its current with the backlight.
- Cue shapes, splash, pulsed EXERCISE tone and 30 s reminder, night-mode blanking interval, auto power-off: undecided or untested.
- MARK storage and export; the production pin for MARK now that GPIO9 is the BOOT pad.
- Battery thresholds, TPS63900 EN-low behaviour, divider accuracy on the ESP32-C6 ADC.
- Float cost on the C6 (no FPU) for the filter and the labeller; the CPU-863 misaligned-access errata (affects v0.2) (`esp32c6-evaluation.md`).
- Bring-up display, tone and switch not yet confirmed by eye and ear.
