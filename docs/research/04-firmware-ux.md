# 04 - Firmware and UX design: 121.5 MHz ELT sniffer for SATER

Status: research draft. Chip-independent: the firmware assumes an RF front end that
provides (a) an RSSI sample every 10-50 ms and (b) demodulated audio.

Scope (per user): two channels only: **121.500 MHz = REAL (SATER search)** and
**121.375 MHz = EXERCISE (training/test)**. No other band. The two are 125 kHz apart
(arithmetic: 121.500 - 121.375). The project owner confirmed that 121.375 MHz is an
authorised exercise frequency (stated by the owner; I could not find a published
source for it). Per the project owner, exercise beacons on 121.375 MHz transmit the
**same signal as real ELTs** (same swept AM tone), so one swept-tone detector parameter
set serves both channels (stated by the owner, no published source found; still
**[U]**). Only the RSSI calibration is kept per channel, because the front end may
respond differently at the two frequencies.

Legend: **[V]** verified against a source I actually read this session (URL given);
**[U]** unverified (from memory, judgment, or a source I could not retrieve);
**[A]** assumption used for arithmetic, to be replaced by measured values.

---

## 0. Source status (read this first)

| Claim | Status | Source |
|---|---|---|
| 121.5 MHz ELT alarm is AM (A3X/N0N), audio is a tone swept **downward 1600 Hz -> 300 Hz**, **2-4 sweeps/s** | **[V] secondary only** | https://en.wikipedia.org/wiki/Emergency_locator_transmitter (cites ISED RSS-287 and an EBC-502HM spec sheet; I did not read those) |
| ICAO Annex 10 Vol V: 121.5 MHz is kept on ELTs "to allow homing" | **[V]** | https://www.skybrary.aero/articles/emergency-locator-transmitter-elt |
| Satellites no longer process 121.5 MHz alerts (since 2009), so 121.5 is homing-only | **[V]** | https://en.wikipedia.org/wiki/Cospas-Sarsat |
| US rule requires a 121.5 MHz homing beacon per the RTCA document; no audio details in the rule | **[V]** | https://www.law.cornell.edu/cfr/text/47/87.199 |
| Primary text of ICAO Annex 10 Vol V ch. 2, FAA TSO-C91a, EUROCAE ED-62, RTCA DO-183, Cospas-Sarsat docs for the exact sweep range minimum, sweep rate, modulation factor and duty cycle | **[U] not retrieved** (ICAO URL 404, FAA PDF 403, RSS-287 redirected, Cospas-Sarsat site did not list it) | To do: obtain from the national authority (DGAC/EASA) or a library with ICAO access, then replace the Wikipedia citation |
| nRF52840: Cortex-M4F 64 MHz, 1 MB/256 kB, BLE5, 52 uA/MHz, 0.4 uA System OFF, 1.5 uA System ON (RTC) | **[V]** | http://docs.nordicsemi.com/r/bundle/ps_nrf52840/page/keyfeatures_html5.html |
| Embassy (Rust async) supports nRF52/53/91, STM32, RP2040; executor sleeps when no task is ready | **[V]** | https://embassy.dev/ |
| MCUboot is an OS-agnostic secure bootloader with Zephyr, Mynewt, NuttX, Mbed, Espressif ports | **[V]** | https://docs.mcuboot.com/ |
| PlatformIO has a "native" platform to "run unit tests on the host" | **[V]** | https://docs.piolabs.com/hardware/platforms |
| Amplitude-comparison DF systems: "overall bearing accuracies of 2 to 10 deg (rms) have been reported" (professional fixed/vehicle systems, not handhelds) | **[V]** | https://en.wikipedia.org/wiki/Radio_direction_finding |

Items I recall but could **not** verify, and which this doc therefore only uses as
marked hypotheses: minimum sweep range of 700 Hz, modulation factor >= 85 %,
modulation duty cycle 33-55 %, ELT ground tests only in the first 5 minutes of the
hour, 48 h minimum operating life. Do not hard-code any of them until read in a primary
document.

Open question to the RF teammate (`signal-rf`): the sweep repeats at 2-4 Hz. If the
receiver AGC/RSSI time constant is of the order of 100-500 ms, the sweep (strong
spectral energy change) can *pump* the AGC and put 2-4 Hz ripple on RSSI. The RSSI path
needs either a slow, AM-immune detector (carrier-envelope averaged over >= 20 ms) or
firmware that knows the AGC time constant. [U - hardware dependent]

---

## 1. UX

### 1.1 Design principles
1. Eyes-free first: everything essential is also audible (searchers watch terrain, not a screen).
2. Zero tuning: only two fixed channels chosen by one physical switch, no gain knob, no menus in the field.
2b. Never mistake exercise for real: the channel is visible, audible and tactile at all times (section 1.6).
3. Glove/rain-proof: physical buttons only (no touchscreen), large and tactile, accidental-off protected by long press.
4. Fail-safe: the ELT-pattern detector adds confidence, it never *hides* a carrier.
5. Monotonic feedback: moving toward the source always raises the displayed level, whatever the attenuator did underneath.

### 1.2 Controls: 1 channel switch + 3 buttons

**CHANNEL switch (dedicated, physical)**: a 2-position slide (or toggle) switch with a
positive detent, large enough for gloves, recessed or with raised side walls so it cannot
be flipped by a pocket/bag. Labelled on the case, bilingual, with colour *and* shape:

| Position | Label | Case marking |
|---|---|---|
| A | `REEL / REAL  121.500` | plain/solid marking |
| B | `EXERCICE / EXERCISE  121.375` | hatched/striped marking (orange paint is a bonus, but the shape must work without colour) |

Why a switch rather than a button: the position *is* the state. It can be read by touch
and by eye without waking the screen, it survives battery changes and power cycles with
no stored setting that could be stale, and it cannot silently toggle. The MCU reads the
switch at boot and continuously (50 ms debounce); the display always reflects the
switch. [U - judgment; no source]

If a switch is not possible (case/sealing), the fallback is a dedicated, clearly marked
button (`CANAL / CHANNEL`), long-press 1 s to toggle, with the choice stored in
non-volatile memory (CRC-protected) and restored at power-on, announced as in 1.6.

| Button | Short press | Long press (>= 1 s) |
|---|---|---|
| **1 POWER** (big, left) | Night mode on/off | Hold 1 s: power on; hold 2 s: power off (with on-screen countdown) |
| **2 AUDIO** (centre) | Volume step: off / low / medium / high (wraps; visual stays active when off) | Toggle audio type: *tone* (pitch follows level) / *raw* (demodulated audio) |
| **3 MARK / MARQUER** (right) | Log a mark (level, attenuation, time, optional heading); short confirmation beep + icon | Reset peak hold and re-arm auto-ranging ("RAZ / RESET") |

Setup (language, battery chemistry, calibration entry, BLE on/off): hold buttons 1+3 while
powering on. The channel is never changed from setup; only the CHANNEL switch does it. This keeps the field UI menu-free and prevents accidental changes.

One-encoder alternative (rotate = volume, press = mark, long = night) is possible but a
rotary knob is harder to use with gloves and in rain; I recommend three buttons. [U - judgment]

### 1.3 Display
Preferred: reflective/transflective monochrome display readable in direct sun with
near-zero static power (e.g. a memory-in-pixel LCD) plus a dim amber/red LED backlight
for night. Rejected: e-paper (slow refresh, bad for live bar graph); OLED (poor in
bright sun, current rises with lit pixels). [U - from memory; verify datasheet current
of the chosen LCD, I could not retrieve a Sharp memory-LCD document]

Single main screen (landscape), no paging. The top band (about 25 % of the height) is the
**persistent channel banner**, always drawn, never hidden by any other element, and
shown in every mode including night mode (see 1.6):

```
REAL (switch A):
+--------------------------------------------+
|#### REEL / REAL   121.500 ##################|  solid black band, white text
| [ELT]  ATT 30 dB                  [BAT ###.]|  status line
| [#########################|........] <-peak|  bar graph (compensated level) + peak tick
|   PLUS CHAUD / WARMER  (up arrow)   M:07   |  trend + mark counter
+--------------------------------------------+

EXERCISE (switch B):
+--------------------------------------------+
|//// EXERCICE / EXERCISE  121.375 ///////////|  diagonal-hatched band, black text on white box
| [EXO]  ATT 30 dB                  [BAT ###.]|  status line ("EXO", not "ELT")
| [#########################|........] <-peak|  bar graph drawn with a DASHED outline
|   PLUS CHAUD / WARMER  (up arrow)   M:07   |  "EX" watermark in the corner
+--------------------------------------------+
```

- **Status icon**: `ELT` in REAL, `EXO` in EXERCISE (swept-tone confirmed), `PORTEUSE / CARRIER` (carrier, no ELT pattern), blank (nothing). Bar graph appears for both.
- **Bar graph** shows the *attenuation-compensated* level (see 2.3), roughly 60-80 dB span, with a **peak-hold tick** (decays slowly, resettable).
- **Trend text**: "PLUS CHAUD / WARMER" or "PLUS FROID / COLDER" (hot/cold game), computed over about 5 s with 1-2 dB hysteresis, plus an up/down arrow so it works without reading.
- **"TRES PRES / VERY CLOSE"** banner when the total attenuation is at its maximum step and level is still high.
- **Battery**: 4-segment icon plus blinking `BAT FAIBLE / LOW BAT` at the low threshold.

Bilingual labels (compact, icon-first; both languages shown where space allows, otherwise
selected at setup):

| EN | FR |
|---|---|
| ELT BEACON | BALISE ELT |
| CARRIER | PORTEUSE |
| PEAK | PIC |
| ATTENUATION | ATTENUATION |
| WARMER / COLDER | PLUS CHAUD / PLUS FROID |
| VERY CLOSE | TRES PRES |
| MARK | MARQUER |
| RESET | RAZ |
| NIGHT | NUIT |
| LOW BATTERY | BATTERIE FAIBLE |
| OFF | ARRET |
| REAL | REEL |
| EXERCISE | EXERCICE |
| CHANNEL | CANAL |

Use a font with accented glyphs for production (TRÈS PRÈS, ARRÊT).

### 1.4 Night mode
Short press on button 1. Inverts to a dark background, enables a dim amber/red backlight
(preserves dark adaptation; common practice, no formal citation [U]), lowers beep
loudness cap, and **blanks the screen after 10 s of no change** while audio continues
(wakes on any button or a >= 6 dB level jump). Backlight is never on by default in daylight.

Channel visibility in night mode: because a single-colour dim backlight cannot carry
the real/exercise distinction, the distinction is carried by **shape and text, not
colour** (solid vs hatched banner, `ELT` vs `EXO`, solid vs dashed bar outline). In
night mode the banner stays at *minimum but non-zero* contrast, and blanking applies to
the content area only: **the channel banner is never blanked** while the unit is on (a
few pixel rows on a reflective display cost negligible power [U]). In EXERCISE the
audio reminder (1.6) continues even when the screen is blanked, so the channel is still
known by ear.

### 1.6 Channel selection, confirmation and anti-confusion behaviour

**Rule: the firmware always tunes to whatever the CHANNEL switch says, and says so.**

1. **At power-on**: read the switch, tune, show a **full-screen channel splash for 2 s**
   (the banner text at maximum size), then play the channel cue (below). Splash is
   skipped only by a button press, never by timeout shortening.
2. **On switch change while running**: immediately mute, blank the content for the PLL
   settling time (value to be supplied by the RF design [U]), reset *all* channel-dependent
   state (RSSI filters, auto-range, peak hold, trend, sweep-detector score, mark counter
   display), show the full-screen splash for 1.5 s, play the cue. Pending peak/marks of
   the old channel are never carried over.
3. **Audio cues (distinct, short, independent of volume setting except "off")**, played at
   power-on and on every switch change; a minimum volume floor applies so the cue is
   always audible (unless headphones are plugged, then the cue goes to the headphones):
   - **REAL**: one long, low, steady note (about 1 s, low pitch) - "serious, single".
   - **EXERCISE**: three short, high-pitched beeps (about 100 ms each) - "playful, triple".
   Exact pitches/durations to be tuned so they differ clearly for people with hearing loss
   and in wind. [U - design proposal, not tested]
4. **Ongoing audio difference in EXERCISE**: the search tone uses a *pulsed* timbre
   (interrupted, ticking) instead of the continuous tone used in REAL, and a short
   double-chirp reminder is played every 30 s while in EXERCISE (REAL has no reminder, to
   keep the real-alert audio uncluttered). In *raw* audio mode the beeps are still the
   reminder.
5. **Visual difference**: hatched banner, `EXO` instead of `ELT`, dashed bar-graph outline,
   `EX` watermark, and **no** "TRES PRES" real-alert styling (it reads `EXERCICE - TRES
   PRES`). An optional bi-colour LED (e.g. steady for REAL, blinking for EXERCISE) adds a
   redundant channel for people looking elsewhere; shape/text must remain the primary cue
   (colour-blind users, night mode). [U - judgment]
6. **Marks and logs** are tagged with the channel (`ch=REAL|EXO`); exercise marks are
   stored but visually flagged so they cannot be mistaken for real marks in post-analysis
   or on a phone export.
7. **No automatic channel scanning.** Scanning would hide which channel a detection came
   from and double the front-end duty. A hit on the *other* channel is not detected, by
   design: the user chooses the channel with the switch.
8. **Refuse silent state**: if the switch reads an invalid/bouncing state for more than
   200 ms, the screen shows `CANAL ?` and the receiver mutes rather than guessing.

### 1.5 Field workflow ("first signal" to within about 10 m)

| Phase | What the user does | What the device does |
|---|---|---|
| 0. Power on | Set the CHANNEL switch first (REEL for real SATER, EXERCICE for exercises); hold button 1 | Full-screen channel splash + cue (1.6), then boot info: version, unit ID, battery, language. Self-test (noise floor, battery). Ready in < 3 s (+ splash). |
| 1. Detect | Stand still, slow 360 deg turn | Raw audio is audible; `ELT` icon appears when the swept pattern is confirmed (about 1-2 s); otherwise `PORTEUSE`. |
| 2. Coarse bearing | Sweep slowly, stop at max, press MARK | Bar graph + peak hold + pitch rise. "Sweep slower" hint if rate-of-change is too high (needs gyro; otherwise a fixed hint at boot). Mark stores level, attenuation, optional compass heading. |
| 3. Approach | Walk along the bearing, re-check every 100-200 m | Auto-ranging keeps the bar mid-scale; WARMER/COLDER trend; `ATT` rises as you get closer. |
| 4. Close-in (about 100 m -> 10 m) | Sweep again, use body shadowing | Attenuator at max steps; pitch is steep per dB; peak hold resets itself when attenuation changes by >= one step (stale reference). |
| 5. Localise | Reduce the search radius, press MARK at the maximum | `TRES PRES / VERY CLOSE` banner when the front-end is at its least sensitive setting and level is still high; wreckage normally audible/visible at this point. |

---

## 2. Signal processing

### 2.1 Chain overview

```
RSSI (10-50 ms) -> to dB (0.1 dB integer units) -> add attenuation offset
 -> median-of-5 (impulse rejection) -> asymmetric IIR (fast attack, slow release)
 -> bar graph, peak hold, trend, tone synth, mark logger

Demod audio (fs about 8 kHz, AC-coupled) -> Goertzel bank 300-1600 Hz
 -> ridge tracker -> periodicity check -> ELT score 0..1 -> status icon
```

Fixed-point friendly (int16/int32): supports a Cortex-M4F (nRF52840 has an FPU [V]) and
cheaper M0+ parts with no FPU. [U for M0+ - not researched]

### 2.2 RSSI filtering
1. Convert to dB first; all filtering in the log domain.
2. **Median-of-5** removes lightning/ignition/motor impulses and the one-sample glitch after an attenuator switch (also blank 2-3 samples after a switch).
3. **Asymmetric IIR** on the median output: attack tau about 60-100 ms, release tau about 400-800 ms. Keeps the display steady but reacts quickly when the antenna points at the source.
4. Separate **fast** path (attack tau about 30 ms) used only for the audio pitch, because the operator is listening while sweeping.
5. **Group-delay warning (accuracy)**: with a 100 ms attack lag and a 90 deg/s sweep, the apparent peak lags the true pointing by about 9 deg (simple arithmetic: 0.1 s x 90 deg/s). Hence the fast path and the "sweep slowly" hint (see 5).

### 2.3 Auto-ranging / attenuator control
The attenuator (or gain steps) is switched by a state machine so the user never sets sensitivity:

- **Compensated level** `L = rssi_dB + attenuation_dB` is what is shown, kept for peak hold, trend and pitch. Result: the bar rises when approaching the source regardless of range changes.
- **Up-step (more attenuation)**: if raw RSSI > 85 % of detector range for 2 consecutive samples -> add one step (fast, < 100 ms) to avoid front-end overload/AGC distortion.
- **Down-step (less attenuation)**: if raw RSSI < 25 % of range continuously for >= 1.5 s -> remove one step.
- **Hysteresis + dwell**: after any switch, ignore further switching for 300 ms; thresholds are separated by >= 10 dB so one step cannot immediately trigger the opposite step.
- **Per-unit calibrated step sizes** (see 4.5); an uncalibrated attenuator step error shows as a visible jump in the bar at each switch.
- **Test to enforce**: bounded switches per minute for a stationary signal (property test on host, section 4.4).
- Overload indicator (`OVL`) if at maximum attenuation and still saturated.

### 2.4 Peak hold
- Peak value `P = max(L)` with decay of about 1 dB per 3 s after a 5 s hold. Reset: long-press MARK, or automatically after a >= 20 dB drop (new search) or ~30 s without signal.
- Because the peak is stored in compensated dB, an attenuator change does not invalidate it (only the per-unit calibration error remains).

### 2.5 Detecting the ELT swept tone (noise and other-carrier rejection)

Target signature (from the Wikipedia ELT article [V, secondary]): AM carrier, audio tone swept downward from 1600 to 300 Hz, 2-4 sweeps per second. Unverified details to confirm from ICAO Annex 10 / TSO-C91a / ED-62 before hard-coding: minimum sweep span, modulation factor and duty cycle [U].

Proposed detector (all constants are configurable; defaults below are working values):
1. Sample demod audio at **8 kHz** [A: Nyquist for 1.6 kHz with margin], remove DC, normalise by a slow RMS estimate so level does not matter.
2. Every **10 ms hop**, run a **Goertzel bank** of about 24 bins over 300-1600 Hz (about 55 Hz spacing) on a 25 ms (200-sample) window. Cost about 0.5 MMAC/s - negligible. [A: my estimate]
3. **Ridge tracking**: take the strongest bin per frame; accept the frame only if the peak is >= X dB above the bin median (noise floor).
4. **Descending-ramp test**: count runs of frames where the peak bin moves monotonically down (allow single-bin jitter). A sweep lasts 250-500 ms (from 2-4 sweeps/s) so a valid run is 25-50 frames.
5. **Periodicity test**: the up-jump (sweep restart) must recur every 250-500 ms with low jitter (e.g. coefficient of variation < 20 %).
6. **Score**: exponential integrator of "valid sweeps" per second -> `ELT` icon when score > 0.7 for >= 1 s; hold 3 s after dropout. Thresholds tuned on real recordings (see 4.4) - none of these are verified numbers.
7. **Outcome**:
   - `ELT`: swept pattern confirmed. Louder/higher priority styling.
   - `CARRIER`: RSSI above floor but no pattern (voice on 121.5 guard, CW, spurious, unmodulated beacon, damaged/low-battery ELT with off-nominal sweep). Never suppressed.
   - Voice and music have formant structure and no 2-4 Hz monotone descending ramps, so should fail the ridge/periodicity test. [U - to validate with recordings]
8. Do **not** use the audio level to drive the bar graph; use RSSI. The demodulator's audio level depends on the modulation depth.

**Channel handling in the detector** [U - design proposal]:
- **One shared parameter set** for both channels (sweep range/rate window, ridge threshold, score thresholds), because exercise beacons transmit the same swept AM tone as real ELTs (per the owner). The only per-channel items are the RSSI calibration table and noise-floor offset (see 4.6), since the front end may respond differently at 121.500 and 121.375.
- The detector **only labels** the signal (`ELT` in REAL, `EXO` in EXERCISE vs `CARRIER`). It **never hides, mutes or gates a carrier**, on either channel, because the sweep figures themselves are still unverified (section 0); a beacon whose sweep deviates from the assumed window must still show up in the bar graph and tone as `CARRIER`.
- Detector state (ridge track, periodicity history, score) is **reset on every channel change**, and the score never carries across channels.
- Thresholds are tuned on real recordings of ELT/exercise-beacon signals. Recordings on 121.500 must be taken **off-air or with a cable**, never by transmitting a test beacon on 121.500 (see the test-safety note in 4.6).

Alternative cheaper detector if the MCU is tight: zero-crossing period tracking per 10 ms frame instead of Goertzel; it is less robust in noise. [U]

### 2.6 Logging (optional)
- On MARK, and one summary row every 10 s while a signal is present: `t_ms, unit_id, channel (REAL|EXO), att_dB, L_dB, elt_score, heading_deg (if magnetometer)`.
- Size: 12 h / 10 s = 4,320 rows x about 50 B about 216 kB [A: arithmetic], fits an external flash ring buffer; internal flash on a 1 MB MCU is possible but competes with OTA slots.
- **GPS**: not on the unit in v1 (extra 3-25 mA depending on duty [A], cold-start time in a canyon). Instead, **BLE log export to the volunteer's phone**, whose own GPS annotates the marks (Phase 2). [U - judgment]
- Privacy: no personal data stored; only the unit ID and mission timestamps.

---

## 3. Low-power strategy

### 3.1 Principle
The RF front end and the speaker dominate the budget, not the MCU. nRF52840 [V]: active 52 uA/MHz at 64 MHz gives about 3.3 mA; at a 5 % duty that is about 0.17 mA; System ON idle 1.5 uA, System OFF 0.4 uA. Deep MCU sleep tuning therefore buys almost nothing during an active search; the effort goes into (1) front-end current, (2) audio amplifier, (3) backlight, (4) a hard-off state.

### 3.2 Techniques
1. **Event-driven tick** (20 ms timer, RTC-based) with `WFI` between ticks; CPU awake for audio DMA blocks (16 ms) only. RAM-retention sleep is fine; no need for "deep" modes. Embassy-style async executors sleep automatically when nothing is ready [V for Embassy]; in C++ use the vendor idle hook.
2. **Display**: draw only on change, <= 5 Hz; low-power reflective display; backlight off by default; auto-off 5 s after last interaction.
3. **Audio amp**: shutdown pin asserted whenever no tone is needed (squelch below noise floor); default volume low; headphone jack detect mutes the speaker (headphones need about 10x less power for the same audible level [U]).
4. **ECO scan** (optional, off when a carrier is present): after 60 s with no carrier, duty-cycle the RF front end ~30 % (e.g. 1.5 s on / 3.5 s off). ELTs transmit continuously (the "up to 48 h" operating life is **[U]**), so a 1.5 s window is enough to detect the sweep (>= 4 sweeps at 2-4 Hz).
5. **Hard-off**: MCU in System OFF (0.4 uA [V]) with GPIO wake on button 1 (soft latch). Auto power-off after 2 h of no button press **and** no carrier (configurable; never while a carrier is present).
6. **Avoid**: always-on backlight; Wi-Fi (not needed, high current [U - not measured]); BLE advertising by default (BLE must be off by default). BLE is "free" on an nRF52840 [V: radio on-chip]: enable only from the setup menu or by long-press combo, for log export / OTA, with a 2-minute timeout; radio peak 4.6 mA RX / 4.8 mA TX at 0 dBm [V], negligible if short.

### 3.3 Battery-life arithmetic (all **[A]** unless noted)

Supply rail 3.3 V; converter efficiency 85 % [A]. Medium-volume search profile:

| Load | Average current | Basis |
|---|---|---|
| RF front end + demod, always on | 15 mA | [A] placeholder; replace with RF teammate's measured value |
| MCU + ADC/DMA + timers | 0.7 mA | CPU 5 % duty x 3.3 mA (52 uA/MHz x 64 MHz, [V] datasheet) + 0.5 mA peripherals [A] |
| Display | 0.05 mA | [A] (reflective memory LCD, unverified) |
| Audio, medium volume, tone about 60 % of time | 5 mA | [A] |
| Backlight 3 mA x 15 % | 0.45 mA | [A] |
| Sensors, battery monitor, misc. | 0.3 mA | [A] |
| **Total at 3.3 V** | **21.5 mA = 71 mW** | sum |
| **At battery** (/0.85) | **83.5 mW** | |

Battery options:

| Battery | Usable energy [A] | Typical-profile runtime | Worst-case runtime |
|---|---|---|---|
| 2x AA lithium primary (3.0 V, 2500 mAh usable incl. cold derating) | 7.5 Wh | 7.5 / 0.0835 = **90 h** | 7.5 / 0.146 = **51 h** |
| 2x AA alkaline (3.0 V, 1500 mAh usable at this drain/cold) | 4.5 Wh | 4.5 / 0.0835 = **54 h** | 4.5 / 0.146 = **31 h** |
| 1x 18650 Li-ion (3.6 V, 3000 mAh x 0.8) | 8.6 Wh | 8.6 / 0.0835 = **103 h** | 8.6 / 0.146 = **59 h** |

Worst-case profile: RF 20 mA, audio 15 mA (high volume), backlight 50 % (1.5 mA), MCU 0.7, display 0.05, misc 0.3 = 37.6 mA at 3.3 V = 124 mW; /0.85 = **146 mW**.

ECO scan profile: RF 30 % = 4.5 mA, MCU 0.3, audio 0, misc 0.3, display 0.05 = about 5.2 mA = 17 mW; /0.85 = 20 mW; lithium: 7.5 / 0.020 = **375 h**.

Targets proposed: **>= 24 h** active search worst case on alkaline in cold (met with 31 h under these assumptions, thin margin); **>= 40 h** worst case on lithium (51 h). Sensitivity: every 1 mA of RF current changes runtime by about 4-5 %. These numbers must be replaced by bench measurements; the cell capacities are from memory of datasheets and **not verified** [U]. Alkaline capacity falls sharply in cold weather [U].

Recommendation: 2x AA in a field-replaceable holder (volunteers can swap in the field; no charging logistics for a batch of 10-15), lithium primaries for winter/mountain missions. Li-ion 18650 is a viable alternative if a charging policy exists. [U - judgment]

---

## 4. Software architecture and toolchain

### 4.1 Layering

```
app/          main loop, tick scheduler, UX state machine, screens, i18n tables
core/         PURE C++17, no heap, no HAL includes, deterministic
  rssi_filter, autorange_fsm, peak_hold, trend, tone_mapper,
  sweep_detector, battery_estimator, mark_logger
hal/          interfaces (RssiSource, AudioSource, Attenuator, Display, Buttons,
              Buzzer, Battery, Storage, Clock) + one target implementation
              + one host fake implementation
cal/          per-unit calibration data structs (one table per channel) + CRC, USB-serial CLI
channel/      ChannelConfig {REAL 121.500, EXO 121.375}, switch reader, tune/settle
              sequence, splash + cue player; core receives the channel as an argument
              and holds per-channel state that is reset on change
```

`core/` contains all the logic that decides anything; it can be run on a laptop.

Timing: 20 ms tick; audio capture via DMA, 128-sample blocks at 8 kHz (16 ms); UI redraw <= 5 Hz.

### 4.2 Toolchain comparison and recommendation

| Option | For | Against |
|---|---|---|
| **PlatformIO + C++17 (Arduino-style framework or vendor SDK behind a thin HAL)** - recommended | Largest hobbyist/ham pool; free; one-command build, flash and **host-native unit tests** [V: PlatformIO native platform]; works with nRF52, STM32, RP2040, ESP32 [U for each board] | Arduino cores' sleep support varies per core [U]; the HAL must hide it |
| Zephyr (+ MCUboot, MCUmgr) | Mature power management, BLE stack, signed OTA via MCUboot (MCUboot is OS-agnostic and Zephyr is a listed port [V]) | Steeper learning curve (devicetree, Kconfig, west) for casual volunteers [U - judgment] |
| Rust / Embassy | Memory safety, async model sleeps automatically, supports nRF/STM32/RP2040 [V] | Smaller volunteer pool; learning curve [U - judgment] |
| MicroPython | Easiest to read | Not suitable for the 10 ms DSP loop or low power budget [U - judgment, not measured] |

**Recommendation**: **PlatformIO with a portable C++17 `core/` library** and a thin HAL.
Reasons for volunteer maintainability: a build environment installed in minutes, a language many radio amateurs already know, tests that run without hardware, and the ability to migrate the HAL to Zephyr later without touching `core/`. Pick the MCU after the RF chip is chosen; nRF52840 fits the design (FPU, BLE, 0.4 uA off [V]) but is not mandated.

### 4.3 Coding rules
No dynamic allocation; integer dB (0.1 dB units); all thresholds in one `config.h` with named constants and units; i18n strings in a single table (`EN`, `FR`); `-Wall -Wextra -Werror`, `clang-tidy`; single version string baked in from git tag.

### 4.4 Host-side unit and system tests
- PlatformIO `native` environment runs the Unity/GoogleTest suites on the laptop/CI [V: native platform].
- **Replay tests**: CSV RSSI traces and WAV audio through the `core` pipeline; assert on outputs (ELT flag timing, bar value, peak, attenuator steps).
- **Synthetic generators** (Python): 121.5-style sweep (1600->300 Hz at 2-4 Hz), with white noise, voice samples, CW, steady tone, sweep with +/-20 % rate error, weak battery drift.
- **Closed-loop model**: a software front-end model (attenuator + detector compression + AGC time constant) driven by a simulated approaching source; tests that auto-range switches are bounded and the compensated level is monotone.
- **Property/fuzz tests**: random RSSI sequences must never overflow, never produce NaN, never cause > N switches/min.
- **Golden-file tests** for the UI renderer (text output of the framebuffer), in both channels and in night mode: the banner must be present, with the correct style, in every rendered state (property test: "no frame ever lacks a channel banner").
- **Channel-switch tests**: switching mid-signal resets filters/peak/score; marks are tagged correctly; bouncing/invalid switch state mutes and shows `CANAL ?`; power-on with each position gives the right splash and cue; the cue and reminder schedule are correct for each channel.
- **Hardware-in-loop smoke test** (optional): a script feeding a fixed audio file into the audio input and reading the flag over USB serial.
- **Real recordings**: collect recordings of a real beacon, aircraft voice on 121.5, and local noise to tune thresholds; store in the repo (small).

### 4.5 Updating a batch of 15 units
- Primary path: **USB-C**, with a UF2-style or DFU bootloader (drag-and-drop file or one script flashing all units in sequence) [U - confirm bootloader availability for the chosen MCU]. No Wi-Fi is required.
- Optional: signed BLE OTA via MCUboot/MCUmgr if on Zephyr [V: MCUboot exists; whether swap/rollback modes are used was not confirmed from its docs page]. For 15 units a USB cable and a script are simpler and more robust than OTA.
- Versioning: unit ID + firmware version displayed at boot and in the log; CI-built, tagged releases; a `flash_all.sh` that flashes then verifies the version over serial.
- Config/calibration data lives in a separate flash page that survives firmware updates (CRC-protected).

### 4.6 Per-unit calibration procedure
Goal: map raw detector readings to dB and measure attenuator steps. About 10 min/unit via a USB-serial CLI. Needs a signal source at 121.5 MHz with calibrated output and, ideally, a step attenuator (a club signal generator is enough).
Steps 1-4 are **done at both 121.500 and 121.375 MHz** (the channels are 125 kHz apart,
so front-end filter response, LO/synthesiser spurs and detector slope can differ per
channel; whether the difference is small enough to share one table is **[U]**, to be
checked on the first units; if the two tables agree within about 1 dB on all units, a
single table plus a per-channel offset can replace the doubled work).
1. **RSSI curve (per channel)**: inject an AM carrier (30 % at 1 kHz) at -110 ... -20 dBm in 10 dB steps, attenuator at 0; store a piecewise-linear table (raw ADC -> 0.1 dB). [A: levels depend on the chosen front end]
2. **Attenuator steps (per channel)**: at a fixed level, switch every step and record the insertion loss, store it per step.
3. **Noise floor (per channel)** with a 50 ohm termination (sets the "carrier detected" threshold; spurs or birdies may sit on one channel only).
4. **Audio level (per channel)** with a known modulation depth (sets squelch/Goertzel normalisation).
4b. **Frequency check (per channel)**: confirm the carrier is received centred in the IF passband, using a carrier at the exact channel frequency (LO error in ppm; tolerance is the RF designer's) [U].
5. **Battery ADC**: one point against a multimeter.
6. **Compass** (if fitted): figure-8 calibration, check against a reference bearing.
7. **Switch check**: both positions read correctly, banner and cue correct in each.
8. Write both tables with CRC and unit serial; print a label.
Without a calibrated source: relative calibration against a "golden unit" in a shielded box; the absolute dB would then be uncertain, which does not matter for bearing but affects the distance-trend comparison between units. [U - judgment]

Note on testing with real signals: 121.5 MHz is the international distress frequency; never transmit on it over the air for tests without coordination with the competent authority; use a shielded box or a conducted (cable) injection. [U - established practice, not cited] Likewise confirm with the authority how exercise transmissions on 121.375 MHz are authorised. [U]

---

## 5. Bearing accuracy: error sources and how firmware helps

Wavelength at 121.5 MHz is c/f = 299.79 / 121.5 = 2.47 m (computed), so body, hands and nearby vehicles are within a wavelength and detune/shadow any small antenna.

| Error source | Effect | What firmware can do |
|---|---|---|
| Wide antenna beamwidth / flat peak | Peak position uncertain, +/- 10-20 deg or more with a small handheld antenna [U - antenna dependent, not researched] | Report the **centre of the -3 dB crossings** (two headings, take the midpoint) rather than the instantaneous maximum; requires a compass; quadratic fit in dB around the peak |
| Filter lag in a sweep | Apparent peak behind the true bearing (9 deg example in 2.2) | Fast-attack path for pitch; sweep-rate hint; compensation using known filter delay when a gyro is available |
| RSSI quantisation / noise | Jitter in the peak | Median + IIR; averaging of 3-5 sweeps |
| AGC pumping by the 2-4 Hz sweep (hardware-dependent) | Ripple on RSSI, false peaks | Notch/average at the sweep rate in firmware; ask RF design for an AM-immune RSSI [U] |
| Attenuator switching glitches and step error | Jumps in the displayed level; wrong peak after a switch | Blanking after switch, per-unit step calibration, hysteresis |
| Front-end overload at close range | Compression: peak flattens, bearing smears | Auto-ranging keeps the front end in its linear window; `OVL` flag |
| Multipath, terrain reflections, wreck/aircraft re-radiation (mountains in SATER areas) | Wrong bearing or several peaks | Show *mark history*; flag multi-peak sweeps; encourage a second position (logged marks allow triangulation on the phone) [U - qualitative] |
| Polarisation mismatch (an ELT antenna on a crashed airframe) | Level changes with antenna orientation, not distance | UI advice "rotate the antenna to max" [U]; no firmware fix |
| Operator body effects | Shifts pattern | Mark procedure: always hold the unit at the same posture; no firmware fix |
| Compass errors (iron, wreck, calibration) | Wrong absolute heading (affects logging, not the peak) | Calibration at start-up; magnetic anomaly flag if field strength is out of range [U] |

Realistic expectation: handheld amplitude DF is a *relative* method. Reference
value of 2-10 deg rms [V] is for professional amplitude-comparison systems, not a handheld
Yagi; field accuracy of this device must be **measured** with a known beacon at known
bearings before any number is promised. Proposed validation: 20 bearings per unit on a
test range and statistics (mean error, rms, 95th percentile).

---

## 6. Summary of decisions

1. A dedicated 2-position CHANNEL switch (REEL 121.500 / EXERCICE 121.375) plus three tactile buttons, no touchscreen, no field menus; FR/EN selected at power-on setup. Persistent channel banner (solid = real, hatched = exercise) on every screen and in night mode, full-screen splash and distinct audio cue at power-on and on every switch, pulsed tone + 30 s chirp reminder in exercise, state reset on switch, no scanning.
2. Compensated-level bar graph + peak hold + warmer/colder + pitch; auto-ranging with hysteresis.
3. ELT swept-tone detector is a confidence indicator; carriers are never hidden.
4. Budget: about 21.5 mA at 3.3 V typical; about 54-90 h on 2xAA depending on chemistry [A]; RF and audio dominate, so MCU sleep tuning is low value.
5. PlatformIO + portable C++17 core, host-tested; USB flashing for the batch; per-unit calibration table in flash.
6. BLE off by default; phone app (later) adds GPS/maps.

## 7. Open items needing other agents or primary sources
- Read the primary ELT modulation specs (Annex 10 Vol V, TSO-C91a, ED-62) and replace [U] constants.
- Obtain a recording of an exercise beacon on 121.375 MHz to confirm it matches the real-ELT swept tone (owner states it does; no published source found).
- RF teammate: PLL/synthesiser settling time between channels, per-channel front-end response, RSSI dynamic range/time constant, AGC behaviour at 2-4 Hz, attenuator step values, audio level/bandwidth, current draw of the final front end.
- BOM teammate: display part current, speaker amplifier, battery holder/chemistry.
- Field test plan: recordings of a real ELT and a measured bearing-accuracy campaign.
