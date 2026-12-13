# Reference design research: VK3YNG Foxhunt Sniffer

Researched 2026-12-13. Primary sources only unless marked. Anything not
confirmed in a source is marked **unverified**.

> **Scope update (2026-12-13, supersedes the "121.5 MHz only" text below).**
> The project now has two fixed channels: 121.500 MHz (real ELT) and
> 121.375 MHz (exercise beacons). The 121.375 MHz exercise channel is stated
> by the owner; no published source for it was found (design context in
> `docs/reassessment.md` and `docs/architecture.md`). The "121.5 MHz only" and "single-channel independent implementation"
> wording in sections 4 and 7 predates this decision. The VK3YNG findings
> themselves (sections 1-3, 5, 6) are unchanged.

Sources (S1-S6):

- S1 Author's site: http://www.foxhunt.com.au/
- S2 MK4 manual page (HTML, includes revision history): http://www.foxhunt.com.au/2m_sniffer/manual.htm
- S3 MK4 manual V4.2 PDF (c) 2020 Bryan Ackerly: http://www.foxhunt.com.au/2m_sniffer/manual_V4_2.pdf
- S4 Comparison table MK3/MK4/MicroSniffer: http://www.foxhunt.com.au/microsniffer/vk3yng_sniffer_comparison_table.html
- S5 Other projects: http://www.foxhunt.com.au/other_foxhunt_projects/other_foxhunt_projects.html
- S6 Reseller page: https://www.rdfantennas.com/products/mk4-sniffer/

## 1. Verdict

The device exists. It is a commercial, closed-source product by Bryan Ackerly,
VK3YNG (S3 p.18; S2). It is **not** open hardware or open firmware. The
**concept** (auto-ranging attenuator plus pitch-coded signal tone) is freely
reusable. The firmware, PCB and manual text are not (see section 5).

It already covers 121.5 MHz AM natively, and the manual says so (S3 p.12).
The MK4 is currently unavailable from both author and reseller (S1, S6).

## 2. Hardware (MK4, hardware V4.2)

| Item | Finding | Source |
|---|---|---|
| Type | Synthesised dual-conversion superheterodyne VHF receiver (PLL + VCO) | S4; block diagram S3 p.18 |
| Coverage | 120.000-122.995 MHz and 143.000-149.995 MHz, 5 kHz steps (special builds differ, 1 kHz or 2.5 kHz on some) | S3 p.12, p.18 |
| Modes | AM, unmuted FM, muted FM, RSSI tone (cycled with mode key) | S3, S2 |
| Channel BW | 16 kHz | S3 p.18; S4 |
| Sensitivity | Better than -120 dBm | S3 p.18 |
| Max input | +26 dBm (S3); +24 dBm (S4); +30 dBm (S2 summary). **Sources disagree.** | S3, S4, S2 |
| Front end | V4.2: Qorvo SPF5043Z LNA (V4.1 and earlier: NXP BF1212WR). Mixer redesigned, slightly better IP3 | S2 "Differences between V4.0, V4.1 and V4.2" |
| IF | V4.1/V4.2: 45.1 MHz. V4.0 and earlier: 10.7 MHz. The block diagram in S3 p.18 still shows 10.7 MHz / 455 kHz, so it is stale versus S2 | S2; S3 |
| IF chip | AKM AK2365A (V4.1/V4.2). V4.0: NXP SA615. Earlier: LA8608 | S2 |
| MCU | ATmega168 from MK4 firmware 3.x/4.0 ("Changed processor from ATMEGA88 to ATMEAGA168", spelled so in the source). Earlier used ATmega8/88 | S2 revision history |
| Attenuator | Switched, automatic, about 15 dB per step, 9 steps (0-9). 0 = max sensitivity, 9 = about 135 dB attenuation. Attenuation type (PIN, relay or other) **unverified** | S3 p.3; S4 |
| Signal strength | RSSI from the IF chip rendered as an **audible tone** whose pitch rises with level. Max pitch programmable 2 kHz or 8 kHz. A software algorithm avoids "compression" at high levels | S3 p.3, p.18 |
| Display | 7-segment LED (dual intensity, ambient-light sensor via LDR in the block diagram) showing the range number. Optional keypad LEDs | S4; S3 p.18 |
| Keypad | 13-key water-resistant tactile lexan | S4 |
| Audio | Internal 27 mm speaker, 3.5 mm stereo headphone jack. In headphones one channel is always the RSSI tone | S4; S2 |
| Antenna | BNC. Manual suggests 3-element Yagi (VK3VT design), 10 mm aluminium tube, sample dimensions for 121 MHz and 146 MHz | S3 p.17 |
| Power | 2xAA alkaline or primary lithium (3 V). Li-ion explicitly forbidden (damages unit). NiMH works but is discouraged | S3 p.15-16 |
| Battery life | S3 says 3+ h alkaline, 14+ h lithium. S2 summary says 8+ h alkaline. **Sources disagree**. Note S4 also says 3+ h | S3, S4, S2 |
| Size | 76 x 80 x 25 mm without BNC. Enclosure construction unverified | S3 p.18 |
| Price | **Unverified.** No price on any page; S1 says to request a quote by email (`orders@foxhunt.com.au`), and S6 lists none | S1, S6 |
| eHam review | Not read: the site blocked automated access (Cloudflare) https://www.eham.net/reviews/view-product/3063 | - |

## 3. Measurement method and UX

Method: **single-antenna amplitude (RSSI) homing**. Not Doppler, not
phase-interferometer. The operator sweeps a directional antenna (Yagi) and
listens for the pitch peak. Bearing comes from the antenna pattern. The
receiver supplies the dynamic range so that the pitch stays usable from
far-field to metres from the transmitter (S3 p.3).

Key design idea worth reusing as a concept: **auto-ranging**. When signal crosses a
threshold, one 15 dB attenuator step is inserted and the tone drops back
into the usable pitch window. The range digit is the coarse distance
indicator, the pitch is the fine indicator. Down-ranging is delayed
(configurable 0-5 s, 0 = peak hold) so the operator can sweep without the
range dropping (S3).

What the user does and sees:

- Power on = frequency and mode of memory 1. Hold mode key >1 s to power off.
  Auto power-off after 10 min of no key or no upward ranging (S3).
- Keypad: `F` + 4 digits sets frequency. Keys 1-6 recall memories, long press
  stores. 0 and 9 are volume. `R` forces a manual range. `D-Set` + digit
  selects the range-down delay (S3).
- Display: one digit (range 0-9) plus decimal point as low battery
  indicator (about 2.5 V).
- Audio: pitch-coded RSSI tone. Low-tone mode (tones divided by 4) for users
  with poor high-frequency hearing. Optional Morse announcements of range,
  mode and frequency for blind users (S2).
- Tone filter levels 1-3 (fastest to slowest), "peak extend" for short
  pulsed transmitters of about 40 ms (S2; also the pulsed-TX note linked
  from S1).
- Special modes: ARDF mode (one-minute, five-transmitter cycle sync with beeps),
  band scan between memories 5 and 6 into 4, "Scout" reduced-functionality
  mode for beginners (S3).
- Firmware: version history 2.x to 4.2.02 in S2 (latest listed 4.2 on
  2 Aug 2020, firmware 4.2.02).

## 4. Relevance to 121.5 MHz ELT

- 121.5 MHz is **factory memory 5**, tone mode. S3 p.12: "With an
  appropriate antenna, the sniffer can be used to locate the homing frequency
  of PLB, ELT and EPIRB emergency beacons." Civil Air Patrol use is named in
  the introduction (S3 p.3).
- AM mode is built in, which is correct for 121.5 MHz (ELT homing signal is
  AM-modulated; this is general knowledge, not from the sources).
- Scope decision (user) **[superseded by the banner at the top: now two
  fixed channels, 121.500 and 121.375 MHz]**: this project's independent implementation targets **121.5 MHz
  only**. The wider
  118-137 MHz airband, 406 MHz and 2 m coverage of the original are out of
  scope. The original covers 121.5 MHz with a 120-150 MHz tunable
  receiver; a single-channel receiver is a much simpler problem.

What would need to change for a 121.5 MHz AM-only independent implementation (design implications,
not statements from the sources unless cited):

1. Frequency plan (written for 121.500 MHz alone; the project now has two
   fixed channels, 121.500 and 121.375 MHz, 125 kHz apart): fixed or
   near-fixed 121.500 MHz. No need for a wide VCO or
   tunable front end; a fixed crystal LO (or a small fixed-step synthesiser,
   to allow a few kHz of ELT frequency tolerance) plus a narrow 121.5 MHz
   bandpass filter. The original's front end is specified for 120-150 MHz
   (S3 p.18). The required tuning tolerance is unverified.
2. Detector: AM only. The original's FM and muted-FM modes can be dropped. Its
   signal-strength tone is derived from IF-chip RSSI (S2, S3 p.3), so an AM
   receiver IC with an RSSI output, or an SDR-style envelope measurement,
   serves.
3. Memories, keypad and frequency entry (S3 p.12): drop them. Optional:
   123.1 MHz (SAR auxiliary) as a second channel is unverified for SATER
   procedures. (Superseded: the second channel is now 121.375 MHz, the
   exercise channel stated by the owner, no published source.)
4. Keep the core: auto-ranging attenuator of about 15 dB steps with 0-9
   range digit, pitch-coded tone, configurable range-down delay with
   peak-hold (S3 p.3, S2). These are what make the unit usable from
   far-field to metres from the beacon.
5. Antenna: the manual gives 3-element Yagi dimensions for 121 MHz, 10 mm
   aluminium tube, based on a VK3VT design (S3 p.17).
6. Bandwidth: the original uses 16 kHz channel bandwidth (S3 p.18). Whether
   that suits 121.5 MHz ELT signals, which can be off-frequency, is
   unverified. A wider IF filter is a design decision to test.

## 5. Source, schematics, licence, clonability

- Source code: **not published**. Firmware exists only as a version history
  in S2. No download links on S1 or S2.
- Schematics: **not published**. Only a block diagram and a photo of a prototype
  (S3 p.18; S2). The author's page on MK3 is titled "manual and schematic"
  (`sniffer_3/sniffer_mk3_manual_and_schematic.html`, linked from S5), but I
  did not open it and cannot confirm it contains a schematic. The MK3
  used the MC3362 receiver chip, "no longer available" (S5).
- Licence: **none stated** anywhere read. Manuals carry
  "(c) 2020, Bryan Ackerly, VK3YNG" (S3, every page).
  No licence text means default copyright applies. That is a general
  principle, not legal advice and not verified by the author's statement.
- What can be done: build an independent receiver with the same *concept*
  (auto-ranging, pitch-coded RSSI). Ideas and functional behaviour are not
  copyright, but **patent status is unverified**. Do not copy firmware, PCB
  layout, manual text, or the "VK3YNG" name/branding. For anything closer
  than a concept-level independent implementation, ask the author (`info@foxhunt.com.au`, S3 p.18).
- Other author projects (MK3, MicroSniffer, 2 m and 80 m fox transmitters)
  also state no licence and no source (S5).

## 6. Verified open-source alternatives (starting points, not a substitute)

All found through the GitHub API on 2026-12-13. Licences as reported by GitHub.

| Project | What | Licence | Notes |
|---|---|---|---|
| https://github.com/ayumu-bekki/ardf_144_receiver | ESP32-C6, Si5351A LO, 144 MHz ARDF receiver, includes KiCad PCB, firmware (ESP-IDF C++), case, Yagi design. README in Japanese | CERN-OHL-P-2.0 (GitHub metadata) | Most complete open design. 144 MHz only, so RF front-end would need rework for 121.5 MHz |
| https://github.com/per-magnusson/ROX-2X_Si5351 | Pi Pico + Si5351 LO controller replacing the VCO of the ROX-2X 2 m ARDF receiver, LCD RSSI bar | MIT | Firmware only. Needs the ROX-2X board (http://open-circuit.co.uk/wp/receivers/rox-2x/), not verified by me |
| https://github.com/Capt-Lance/elt-direction-finder | Python + Ionic app, RTL-SDR, detects 121.5 MHz ELT, shows signal strength and plays sound | None stated (all rights reserved by default) | Last push 2017-03-22. Two-line README, quality unverified |

I did not find an open-source clone of the VK3YNG sniffer itself.

## 7. Open points to verify before designing

1. Price and attenuator technology of the MK4 (ask the author, or find the MK3
   schematic page).
2. Resolve the spec discrepancies (+24/+26/+30 dBm; 3 h vs 8 h battery
   life); irrelevant for this independent implementation, relevant only if citing figures.
3. ~~406 MHz homing~~ Resolved: out of scope. The user confirmed SATER
   needs 121.5 MHz only. (406 MHz stays out of scope; "121.5 MHz only" is
   superseded by the two-channel banner at the top.)
