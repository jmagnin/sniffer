# Receiver: signal, link budget, direction finding, R1 chain, R3m fallback

Scope: two AM channels, 121.500 MHz (real ELT) and 121.375 MHz (exercise beacons), receive only. 406 MHz ELTs are out of scope: they send a ~0.5 s burst about every 50 s (Cospas-Sarsat C/S T.001 Issue 4 Rev 9, section 2.2 [primary], https://www.cospas-sarsat.int/images/stories/SystemDocs/Current/T001-MAR-25-2022.pdf), too sparse for RSSI homing. The continuous 121.5 MHz homer is the terminal signal.

Nothing in this document is bench-measured. The tests that would settle the open points are in `bench-plan.md` (A-series).

## Evidence labels

| Tag | Meaning |
|---|---|
| `[primary]` | Read in a datasheet, standard or manual (URL given) |
| `[secondary]` | Wikipedia or another secondary source only |
| `[owner]` | Stated by the project owner, no published source |
| `[second-hand]` | Quoted from a document I did not re-read (named where it matters) |
| `[calc]` | Arithmetic or design reasoning, assumptions stated, untested |
| `[unverified]` | Not checked; includes anything from memory |

## 1. ELT signal facts that drive the receiver

| Fact | Value | Evidence |
|---|---|---|
| Modulation, audio | AM, swept audio 1600 -> 300 Hz, 2-4 sweeps/s, 25-100 mW class | `[secondary]` https://en.wikipedia.org/wiki/Emergency_locator_transmitter |
| Carrier tolerance | 121.5 MHz +-6 kHz | `[secondary]` (same page) |
| Carrier purity | At least 30 % of energy within +-30 Hz over the sweep; the TSO defers to RTCA DO-183 for the rest | `[primary]` FAA TSO-C91a, https://web.archive.org/web/20080704061123if_/http://www.airweb.faa.gov/Regulatory_and_Guidance_Library/rgTSO.nsf/0/e2b1e589c98200f886256dc900695b8c/$FILE/C91a.pdf |
| 406 MHz ELTs carry a 121.5 MHz homer | Waveform per RTCA DO-204 | `[primary]` 47 CFR 87.199, https://www.ecfr.gov/current/title-47/part-87/section-87.199 (read through a summariser) |
| Satellite processing of 121.5 MHz ended 1 Feb 2009; homers are unaffected | | `[primary]` https://web.archive.org/web/20101121070529/http://www.cospas-sarsat.org/index.php?option=com_content&view=article&id=165&catid=29&lang=en |
| Exercise beacons on 121.375 MHz, "same signal as a real ELT" | Frequency and signal | `[owner]`, no published source |
| Modulation depth, duty cycle, exact sweep, tolerance, exercise-beacon power | Not known (DO-183, DO-204, ED-62A are paywalled) | `[unverified]` |
| French SATER: ADRASEC amateurs do beacon radio direction finding | The kit the ground teams use is not known | `[secondary]` https://fr.wikipedia.org/wiki/Plan_SATER |

Consequences for the receiver:

- **Channel spacing is 125 kHz.** A 6 kHz channel filter rejects the other channel easily. Retuning between channels is a 125 kHz step.
- **Filter width versus drift.** ELT +-6 kHz `[secondary]` plus LO error means a 6 kHz filter can clip a legitimate carrier. The VK3YNG sniffer uses a 16 kHz channel filter `[primary]` (manual V4.2 p.18, http://www.foxhunt.com.au/2m_sniffer/manual_V4_2.pdf).
- **The 300-1600 Hz sweep** `[secondary]` sets the audio bandwidth the speaker must reproduce (see `bom.md` for the speaker status) and the 2-4 Hz sweep rate that AGC action must not ripple into RSSI (bench C3).
- **AM envelope** is what the operator listens to, so the receiver needs a true AM demodulator or a credible envelope.

## 2. Link budget and the RSSI range needed `[calc]`

Free-space path loss: FSPL(dB) = 20 log10(d_km) + 20 log10(f_MHz) + 32.44 = 20 log10(d_km) + 74.1 at 121.5 MHz (standard formula). Assumed homer EIRP is +14 dBm (25 mW, ideal) down to -6 dBm (antenna loss, my assumption).

| Distance | FSPL | Level at the antenna |
|---|---|---|
| 10 km line of sight | 94 dB | -80 .. -100 dBm (terrain adds 20-40 dB) |
| 1 km | 74 dB | -60 .. -80 dBm |
| 3 m | 24 dB | -10 .. -30 dBm |

So about -120 dBm to -10 dBm, roughly 110 dB. The VK3YNG sniffer states "better than -120 dBm" sensitivity and 9 attenuator steps of about 15 dB (about 135 dB) `[primary]` (manual V4.2 p.3, p.18).

**RSSI window reasoning.** With auto-ranging (insert one 15 dB step when the detector tops out, remove it after a delay) the detector does not need 100 dB by itself. It needs a window W per range with hysteresis: W >= 2 x 15 = 30 dB. Total coverage = W + N x 15 dB. The design has 6 attenuator settings (0 to 75 dB, i.e. 5 insertable 15 dB steps), so with a 35 dB window the coverage is 75 + 35 = 110 dB. The bench pass value is 35 dB (A1 in `bench-plan.md`); 30 dB is only the derivation. Shielding is needed to reach 100+ dB because leakage, not the parts, limits it. No attenuator part is selected in this document.

## 3. Direction-finding method

- **Method: single-antenna RSSI homing** with a directional antenna. The operator sweeps the antenna and listens for, or watches, the level peak. Doppler and interferometer methods need antenna arrays and more electronics. This is the method of the VK3YNG sniffer `[primary]` (manual V4.2 p.3), see `reference-design.md`.
- **Antenna:** external 3-element Yagi on a BNC connector. Starting dimensions from the sniffer manual (p.17, VK3VT design, 10 mm aluminium tube): tip-to-tip lengths reflector 1237 mm, driven element 1178 mm, director 1118 mm, element spacing 373 mm (boom about 0.75 m), 815 mm RG174 balun `[primary]`. The manual says portable designs vary between 2 and 4 elements, that more elements give better directivity and more precise bearings but are harder to carry, and that three elements are a good compromise. Coax, BNC plug and balun for this project are not specified.
  - A thin tape-measure blade resonates differently from 10 mm tube, so any such version must be re-tuned (nanoVNA or RSSI peak) before copying dimensions `[calc]`.
  - The manual is (c) Bryan Ackerly: cite the numbers, do not copy text or drawings.
  - Bandwidth is no issue: 121.375-121.5 MHz is 0.1 % of the carrier `[calc]`.
- **Realistic accuracy: unverified.** About +-10-20 degrees is my estimate `[unverified]`. The 2-10 degrees rms in Wikipedia is for professional systems `[secondary]` and is not a promise for this device. The pass criterion and protocol are to be agreed with SATER users; field protocol is D in `bench-plan.md`.

## 4. R1, the primary receiver chain (untested)

```
antenna (BNC) -> bandpass / preselector (>= 3 poles) -> switched attenuator (6 settings, 15 dB steps)
              -> optional LNA (SPF5043Z, footprint with bypass) -> ADE-1L+ mixer <- 100 MHz LO (SiT8008)
              -> wideband LC filter at 21.5 MHz -> Si4732-A10-GS tuned at the IF -> AM audio + RSSI
```

The order of the preselector, attenuator and LNA is not fixed by any source here; settle it on the bench. Parts and stock: `bom.md`.

### 4.1 Frequency plan `[calc]`

Low-side injection with a fixed 100 MHz LO (SiTime SIT8008BIF11-33S-100.000000, +-20 ppm). The Si4732 tunes the IF; a 125 kHz retune of the Si4732 changes channel, the LO never moves.

| Channel | RF (MHz) | LO (MHz) | IF = RF - LO (MHz) | Image = LO - IF (MHz) |
|---|---|---|---|---|
| 121.500 (real ELT) | 121.500 | 100.000 | 21.500 | 78.500 |
| 121.375 (exercise) | 121.375 | 100.000 | 21.375 | 78.625 |

Mixer spurs of order m x m (m RF - m LO = IF) fall at RF = LO + IF/m:

| Product | RF, channel 121.500 (IF 21.5) | RF, channel 121.375 (IF 21.375) |
|---|---|---|
| 2x2 | 110.75 MHz | 110.6875 MHz |
| 3x3 | 107.17 MHz (100 + 7.1667) | 107.125 MHz |
| 4x4 | 105.4 MHz (100 + 5.375) | 105.34 MHz (100 + 5.34375) |

- The 2x2 spur lands inside the 108-112 MHz ILS localizer band `[secondary]` https://en.wikipedia.org/wiki/Instrument_landing_system . That 110.75 / 110.6875 MHz carry an ILS channel rests on the band edge plus a memory of channel spacing: `[unverified]`, check an official ILS channel table. The 3x3 and 4x4 spurs sit near the FM broadcast band edge (band occupancy `[unverified]`).
- The ADE-1L+ datasheet figures (Level 3, +3 dBm LO, 5.2 dB conversion loss, IP3 +16 dBm) are `[second-hand]` (minicircuits.com was unreadable). Spur suppression of the 2x2 and 3x3 products at a 100 MHz LO is not in what was read: `[unverified]`.
- A 3.3 V square-wave LO has strong 300 and 500 MHz harmonics, said to fall on military UHF-air and other bands `[unverified]`: use a resistive pad plus a fundamental band-pass.
- 21.5 MHz lying in the 13 m broadcast band is a claim carried from earlier notes with no source `[unverified]`. Measure IF feedthrough at 21.5 MHz.
- The IF filter is a wideband LC filter at 21.5 MHz, about 1-2 MHz wide (a design item, no part). A fixed crystal filter does not fit R1, because the two channels are 125 kHz apart with a fixed LO. Narrow selectivity relies entirely on the Si4732's own channel filter.
- Mitigation chain: a preselector of at least 3 poles, plus bench tests with an ILS-frequency generator on the 2x2, 3x3 and 4x4 frequencies and with a carrier at the 78.5 MHz image (bench A4, A8).

### 4.2 LO accuracy `[calc]`

+-20 ppm of 100 MHz = +-2.0 kHz. There is no TCXO. The per-unit offset is calibrated once and stored in firmware. Against ELT +-6 kHz `[secondary]` and the 6 kHz Si4732 filter, the sum of drift and LO error may exceed what the filter and AFC cover; whether it does is bench A5 (sweep the carrier +-10 kHz around each channel), not a conclusion.

### 4.3 Si4732 properties used

Only document for the Si4732-A10: a 2021 data short. Every AM number below comes from the Si4730/31/34/35-D60 datasheet, a sibling family (https://www.skyworksinc.com/-/media/Skyworks/SL/documents/public/data-sheets/Si4730-31-34-35-D60.pdf `[primary]`), or from Skyworks AN332 (Oct 2024) as quoted in earlier notes `[second-hand]`, not re-read. They are not verified Si4732-A10 data.

| Property | Value | Evidence |
|---|---|---|
| `AM_TUNE_FREQ` range | 149-23000 kHz. The IF must stay at or below 23 MHz: 21.5 / 21.375 MHz fits, a direct 121.5 MHz tune cannot | AN332 `[second-hand]` |
| AM tuning step | 1 kHz | D60 sheet `[primary]` |
| AFC (SW) | Properties 0x3104 / 0x3105: pull-in 115 ppm, lock-in 85 ppm, i.e. about 2.5 kHz and 1.8 kHz at 21.5 MHz (115 ppm x 21.5 MHz = 2.47 kHz; 85 ppm = 1.83 kHz) | AN332 `[second-hand]`, arithmetic `[calc]` |
| AM channel filter | `AM_CHANNEL_FILTER` offers 6 / 4 / 3 / 2 / 2.5 / 1.8 / 1 kHz; 6 kHz is the widest | AN332 `[second-hand]`, D60 sheet `[primary]` |
| AGC | No AGC property is named in a source read here; AN332 is said to list AGC override and AFC properties (names not verified). The mitigation is measurement: a two-signal blocker test reading the AGC index and RSSI with the blocker present | `[unverified]` |
| RSSI | 0-127 dBuV, 1 dB/step; no published AM RSSI accuracy | AN332 `[second-hand]` |
| AM sensitivity | 25 uV EMF | D60 sheet `[primary]` |
| AM supply current | About 15.3-15.4 mA; the two figures disagree between notes and the sheet was not re-read for this document | D60 sheet `[primary]`, unresolved which value |
| Audio output | 60 mVrms in one note, 300 mVrms in another, both attributed to the D60 sheet; not to be relied on until re-read | Unresolved |
| Power-up / tune time | 110 ms power-up; FM seek/tune <= 60 ms; the AM tune time is not stated | D60 sheet `[primary]` |

The AFC pull-in of about 2.5 kHz is smaller than ELT +-6 kHz plus +-2 kHz LO error, so the AFC alone may not cover the sum (bench A5).

Fallback tuner: SI4735-D60-GU (24-SSOP, different pinout, needs a board respin). Whether any other AM tuner reaches 21.5 MHz is not verified.

### 4.4 Attenuator and RSSI window plan

- Switched attenuator, 6 settings of 15 dB (0 to 75 dB); part not selected here.
- Auto-ranging as in section 2: window of at least 35 dB, hysteresis, per-unit and per-channel loss table (A6).
- RSSI source: the Si4732 RSSI. A log detector (AD8310 / AD8307) is the RSSI source only in the R3m fallback (section 5). The AM envelope gives the audible tone.
- The Si4732 RSSI window under AGC is an estimate of about 80 dB sensitivity-to-overload `[calc]`, unverified; trustworthy width, and whether AGC flattens RSSI, are bench A1 and A7.

### 4.5 Key risks (from most to least serious)

1. **R1 is untested:** RSSI window under the Si4732 AGC, image rejection (78.5 / 78.625 MHz), and overload from airband traffic mixing into the 2.3-23 MHz input. Bench A1-A5, A7.
2. **Mixer spur inside the ILS band** (2x2 at 110.75 / 110.6875 MHz) and 3x3 / 4x4 near the FM band edge. Bench A8.
3. **Channel filter versus ELT drift plus LO error** (sections 4.2, 4.3). Bench A5.
4. **LO current and level** at 100 MHz are the weakest numbers: the datasheet gives 3.8 mA typ / 4.5 mA max at 20 MHz only, and about 7 mA more for +3 dBm into the mixer is unverified arithmetic. Bench B5.
5. **ESP32-C6 clock harmonics:** the 3rd harmonic of the 40 MHz crystal is 120 MHz, 1.5 MHz below the channel `[calc]`; keep the radio off, shield the RF block, place it away from the MCU (see `esp32c6-evaluation.md`).
6. **Single-source parts** (ADE-1L+, Si4732): one lifetime buy (see `bom.md`).

## 5. R3m, the paper fallback (not for the batch board)

Built only if R1 fails bench A1-A8.

Chain: ADE-1L+ mixer, Si5351 LO (supradyne), ECS-96SMF21A15 crystal filter (15 kHz, 21.4 MHz IF), IF amplifier, log detector AD8310 (preferred: buffered output, 95 dB range, 0.05 uA shutdown) or AD8307. LO for a 21.4 MHz IF: 142.9 MHz (channel 121.500) and 142.775 MHz (channel 121.375); the Si5351 divide-by-6 gives VCO = 6 x 142.9 = 857.4 MHz `[calc]`. The Si5351 reprograms for a channel change.

**Supradyne** here is the collaborator's definition: LO above the signal, LO = RF + IF `[owner]`. That matches "injection superieure" on French Wikipedia; the word "supradyne" itself was not confirmed in a source.

### 5.1 High-side versus low-side injection at IF 18 and 30 MHz `[calc]`

The image is 2 x IF away from the signal in either case, so the distance is the same for both injections.

| IF | LO high-side (RF + IF) | Image (RF + 2 IF) | LO low-side (RF - IF) | Image (RF - 2 IF) |
|---|---|---|---|---|
| 18 MHz | 139.5 MHz | 157.5 MHz | 103.5 MHz | 85.5 MHz |
| 30 MHz | 151.5 MHz | 181.5 MHz | 91.5 MHz | 61.5 MHz |

(RF = 121.5 MHz.)

- Image rejection of two ideal tuned circuits of loaded Q 30 on the high-side image is about 48 dB (IF 18) and 56 dB (IF 30), estimated, not measured; realistic is 40-50 dB. The benefit is modest because the images are only 36-60 MHz away.
- What high-side buys is a different interference environment, not more distance: the low-side LO and image sit in or next to the FM broadcast band, the high-side LO and image above it. What transmits at 157.5 MHz (marine VHF) and 181.5 MHz (probably the DAB / TV band III region) is from memory: `[unverified]`.
- IF 18 MHz high-side (LO 139.5 MHz) looks safer for the LO; IF 30 MHz gives more image rejection. Not settled on paper: measure.
- Half-IF responses (RF +- IF/2; strength unmeasured). High-side: 130.5 MHz (IF 18), 132.2 MHz (IF 21.4), 136.5 MHz (IF 30), the last in the airband and only about 30 dB down with a 5 MHz-wide 2-pole preselector `[calc]`. Low-side: 112.5, 110.8 (inside the ILS band `[secondary]`) and 106.5 MHz. The ADE-1 datasheet has no spur table. Survey 130.5, 132.2 and 136.5 MHz on the bench (B6).

### 5.2 Si5351 range rules `[second-hand]` (verifier's fix list; datasheet not re-read)

- Outputs go up to 200 MHz; the VCO runs 600-900 MHz.
- 150-200 MHz needs an integer divide-by-4 (MSx_INT = 1).
- Only multisynths MS0-5 can make these frequencies.
- At most two unique frequencies above 112.5 MHz at once.
- Worked cases: IF 30 MHz high-side (151.5 MHz) needs divide-by-4, VCO = 4 x 151.5 = 606 MHz, above the 150 MHz boundary and outside the jitter-characterised range; the R3m choice (142.9 MHz, divide-by-6, VCO 857.4 MHz) is below the boundary.
- The Si5351 output current is specified only up to 100 MHz in its datasheet and is unmeasured at 143 MHz. Its RF level into the ADE-1L+ is unmeasured (+10.4 dBm is ideal-source arithmetic only); use the ADE-1L+ (+3 dBm LO) behind a pad and low-pass filter.

### 5.3 What is missing

- **IF amplifier: no part selected.** About 30-55 dB of gain is needed between the crystal filter and the detector (assumption), and its current is unknown.
- **Stock:** Si5351A-B-GTR and AD8310ARMZ-REEL7 show zero stock (DigiKey, read 2026-12-13, second-hand; Si5351A-B-GTR 2,500 and AD8310ARMZ-REEL7 1,000 were then expected; see `bom.md` for the current status). AD8307ARZ had 1,214 in stock at that reading.
- **Crystal filter:** the only IF with a verified in-stock crystal filter is 21.4 MHz (ECS-96SMF21A15, 15 kHz; ECS-96SMF21A30, 30 kHz). For 18 or 30 MHz no crystal filter was verified. The filter wants a 1.5 kohm termination (ECS datasheet, second-hand) that needs a matching network. Its adjacent-channel rejection is only given as 18 dB at +-25 kHz. Hand-tuning a 3-crystal filter across 10-15 units is real effort.
- **Filter width:** use 12-16 kHz; an LO error of 20 ppm is 1.8-3.0 kHz (about 2.9 kHz at a 142.9 MHz LO), so a few-kHz filter would lose the signal. A TCXO or a calibration step is needed.
- Si5351 level, spurs, current at 143 MHz and phase noise, ADE-1L+ conversion loss and LO drive, and AD8310/AD8307 output swing at 3.3 V against the ADC are all unmeasured.

## 6. Regulatory notes (France, receive only)

- No transmitter is built. A receiver is still "radio equipment" under RED 2014/53/EU `[primary]` (it "emits and/or receives radio waves"), https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32014L0053 . How it applies to a one-off batch of 10-15 units given to volunteers is **unresolved** (ask ANFR); the RED/CE status of the assembled product is open.
- Receiving 121.5 MHz needs no licence `[unverified]` (Legifrance blocked access).
- Exercise-beacon operation is the organiser's responsibility. Never transmit on 121.500 MHz without coordination with the authority.

## 7. Open questions

1. ELT waveform (DO-204A / ED-62A), and the power and tolerance of exercise beacons on 121.375 MHz.
2. Bench result of R1: RSSI window under AGC, blocker behaviour, retune time, AFC pull-in against +-6 kHz plus +-2 kHz, spurs (ILS band) and image. Gate before ordering the batch.
3. Does the AFC plus the 6 kHz filter cover ELT drift plus LO error?
4. Is an LNA needed at all (the need rests on a memory of ITU-R P.372, `[unverified]`)? Measure with and without SPF5043Z on a Yagi at a rural site.
5. Do 110.75 / 110.6875 MHz carry ILS channels (official channel table)?
6. Si4732 AM current (15.3 vs 15.4 mA) and audio level (60 vs 300 mVrms): re-read the D60 sheet.
7. Bearing-accuracy pass criterion, to agree with SATER users, and which direction-finding kit the ADRASEC teams use.
8. RED/CE handling for units handed to volunteers (ANFR).
9. If R1 fails: fund an early R3m breadboard, and choose the IF amplifier.
