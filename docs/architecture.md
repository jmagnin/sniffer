# YotasaweSniffer architecture

Status: **proposal, nothing bench-tested.** Facts that come only from secondary sources or from the project owner are marked **[U]** (unverified). Statuses, stock and prices are DigiKey (some TME) snapshots of 2026-12-13 to 2026-12-27, many second-hand because manufacturer pages could not be read (`bom.md`).
Decisions that replaced earlier ones are in `../CHANGELOG.md`.

Documents: `bom.md` (parts with status and stock), `receiver.md` (signal, frequency plan, R1 and the R3m fallback), `firmware-ux.md`, `power-budget.md`, `battery-liion.md`, `usb-port.md`, `esp32c6-evaluation.md`, `dev-board-waveshare-esp32-c6-lcd-1.3.md`, `bench-plan.md`, `reference-design.md`, `block-schematic.svg`, `pcb-sketch.svg`.

## Requirements (from the owner)
- Two AM channels: 121.500 MHz (real ELT) and 121.375 MHz (exercise beacons, said to carry the same signal as real ELTs **[U]**, no published source). 406 and 243 MHz are out.
- Receive only. Minimalist, intuitive, glove-friendly UX. **4-5 h of consecutive sniffing.** Bearing accuracy, robustness and availability drive choices.
- At most 100 x 100 mm, solid, ideally waterproof. Batch of 10-15 units, reasonable budget. Parts may come from China.
- Independent implementation of the VK3YNG Foxhunt Sniffer concept (auto-ranging RSSI, range indication, pitch tone). Its public manual was read and the starting antenna dimensions are cited from it; no firmware, PCB, text or name is copied. MIT licence.

## Design
| Block | Choice | Notes | Confidence |
|---|---|---|---|
| DF method | Single-antenna RSSI with an external 3-element Yagi on a BNC | Elements 1237 / 1178 / 1118 mm, spacing 373 mm (VK3YNG manual p.17); boom about 0.75 m is our arithmetic (2 x 373 mm), not a manual value; coax and balun not specified. Accuracy is **[U]**: +-10-20 deg is our estimate. | High on method, low on accuracy |
| Receiver R1 (primary) | Bandpass filter, optional bypassable LNA, ADE-1L+ mixer, fixed 100 MHz LO (SiT8008), wideband 21.5 MHz LC filter, Si4732 tuned at the IF (21.500 / 21.375 MHz), switched attenuator | Details and spur arithmetic in `receiver.md`. Channel change is a 125 kHz retune of the Si4732, and **the RSSI is read from the Si4732 over I2C** (no separate detector in R1). The LNA is a footprint with bypass; populating it (SPF5043Z, 25 mA at 3 V) is decided after the bench. | **Low-medium** until bench A1-A8 pass |
| Fallback R3m (paper design) | ADE-1L+, Si5351 LO (LO = RF + IF), 21.4 MHz crystal filter, IF amplifier, AD8310/AD8307 log detector | **No IF-amplifier part is selected**; Si5351A-B-GTR and AD8310 show zero stock. Not for the batch board. | Low |
| MCU | **ESP32-C6, ESP-IDF v5.5.7** | Batch: ESP32-C6-MINI-1-N4 (or -H4). Prototype: the owner's Waveshare ESP32-C6-LCD-1.3 board. No FPU, no DAC (tone is PWM), 3.0-3.6 V. Radio never started (Wi-Fi stack excluded with a minimal build). See `esp32c6-evaluation.md`. | Medium |
| Firmware | Portable header-only C++17 `firmware/core` with host tests (`make -C firmware test`); ESP-IDF bring-up project `firmware/esp32c6-bringup` | Detector only labels (ELT/EXO vs CARRIER), never mutes a carrier. | Medium |
| Power | One protected Li-ion 18650 (Jauch LI18650JLS HB 3.35AH PROTECTED) in an MPD BH-18650-PC-E holder behind a gasketed printed door, **charged at home in an external charger**; TPS63900DSKR buck-boost to 3.3 V (backup TPS63802DLAR) | No on-board charger or charge port. Firmware shutdown near 3.0 V (the cell's protection cuts at about 2.5 V, the converter regulates to about 1.65 V). Battery level by a divider. See `battery-liion.md`. | Medium |
| USB | Data-only USB-C (GCT USB4105-GF-A) inside the battery compartment, ESD protection, 22/33 ohm series footprints, 2 x 5.1 kOhm CC resistors, VBUS not connected, BOOT (GPIO9) and reset pads reachable | Flashes and loads firmware. Enumeration with VBUS unwired is an inference to confirm. See `usb-port.md`. | Medium |
| Channel control | Detented SPDT switch (Knitter MTE 106 D, backup E-Switch 200AWMSP1T1A1M2QE), both throws to separate MCU inputs; banner always visible (**orange solid for a real search, green hatched for an exercise**, owner's colours), different sounds | The MTE's IP67 rating and contact form are **unverified** claims. Open wire reads Unknown. | High on UX |
| Controls | 3 buttons (POWER, AUDIO, MARK), MEC 3FTH9 under a printed boot | IP67 claimed, unverified. See `firmware-ux.md`. | High on UX |
| Display | **Colour TFT (owner, 2026-12-27: the final product needs the colour banner, orange real / green exercise)**. The dev board's 1.3 in IPS ST7789V2 240 x 240 is the reference; baseline product panel Newhaven NHD-1.5-240240AF-CSXP (see `bom.md` section 3), not yet bought | A backlit TFT is hard to read in direct sun (general knowledge): readability is an open risk to bench-test. About 102 mA with the backlight at full brightness (model; the backlight is 100 mA typ), the largest single load, so dimming it matters. The Sharp memory LCD is monochrome and is no longer an option. | Low until a panel is chosen |
| Audio | PAM8302AASCR; speaker **open** (bench-listen CMS-405-158N-67 IP67 against PUI AS04008PS-4W-WR-R) | IP67 speakers respond from about 680 Hz while the ELT sweep goes down to 300 Hz **[U]**. | Low-medium |
| Mechanics | 90 x 90 mm PCB in a 100 x 100 mm sealed case: RF in a shield can near the BNC, battery holder on the back, 3D-printed shell with an O-ring door (NBR or EPDM, no chloroprene or oxime-cure silicone near the LCD polarizer) | No verified catalogue case fits; Amphenol 112575 BNC with gasket and cap, Jacob JDAE12PA/SW vent (IP66/IP68 per DigiKey). Thickness stack unchecked. | Concept only |
| LO accuracy | No TCXO; calibrate the 100 MHz LO offset once per unit | +-20 ppm of 100 MHz is 2 kHz against +-6 kHz ELT drift **[U]** and the Si4732 AFC pull-in of about 2.5 kHz. | Medium |

## Top risks, in order
1. **R1 is untested.** RSSI window under the Si4732 AGC, mixer spurs, image rejection, overload from airband traffic. R1 has only a wideband LC filter at 21.5 MHz, because two channels 125 kHz apart cannot share a fixed 7.5-15 kHz crystal filter.
2. **A mixer spur inside the ILS band.** The 2 x 2 product falls at RF 110.75 MHz (121.500) and 110.6875 MHz (121.375), inside the 108-112 MHz ILS localizer band; 3 x 3 at 107.17 MHz, 4 x 4 at 105.4 MHz. Arithmetic, not measured. The preselector needs at least three poles and an ILS-frequency test.
3. **Channel filter versus ELT drift.** The Si4732's widest AM filter is 6 kHz and ELT drift is about +-6 kHz **[U]**. Mitigation: the Si4732 AFC plus a per-unit LO calibration.
4. **ESP32-C6 next to a 121.5 MHz receiver.** The 3rd harmonic of its 40 MHz crystal is 120 MHz and a 160 MHz CPU clock is 4 x 40 MHz (arithmetic only, unmeasured); its ADC (+-40 mV calibrated error at the 3.3 V range) matters for the battery divider and for a log detector in R3m, not for R1's RSSI; no FPU; errata CPU-863 applies to v0.2.
5. **Waterproofing is unproven.** IP67 on a switch, speaker or button covers the component, not the printed case; no sealed 18650 holder exists; the BNC and its cap are unverified.
6. **Supply and lifecycle.** Si5351A-B-GTR and AD8310ARMZ-REEL7 show 0 stock; lead times of 18-28 weeks on the ADE-1L+ and the cell (the display panel is being researched); manufacturer lifecycle pages were not readable for most parts; single-source parts (ADE-1L+, Si4732, and the display panel once chosen) need one lifetime buy; the cell ships by ground only.
7. **ELT waveform and bearing accuracy are unverified.** The detector only labels, never gates. Measure accuracy in the field.

## Open owner decisions
1. Which colour TFT panel for the product, and how to keep it readable in sun (brightness, window, hood).
2. The temperature the 4-5 h applies to, and the minimum operating temperature (the display, the IP67 speaker and the Si4732 sheet are rated to -20 C).
3. Does "100 x 100 mm" mean external, how thick may the case be, and the IP target (IPX4 splash or IP67 immersion)?
4. One large purchase given the lead times (about 30 ESP32-C6 modules, 25 Si4732, 25+ ADE-1L+, 20+ displays, cells and spares).
5. Speaker, after the bench listen test; whether to populate the LNA, after the bench.
6. Bearing-accuracy pass criterion and protocol (to agree with SATER users).
7. Does the POWER button gate the converter during flashing? Does USB also power the unit (not recommended: it needs two ideal diodes to avoid back-charging the cell)?
8. R3m: paper fallback only, or fund an early breadboard?
9. The name (the word "Sniffer" resembles the VK3YNG product name) and regulatory handling (RED/CE) for units given to volunteers.

## Next steps
1. Breadboard R1 (ADE-1L+, 100 MHz oscillator through a pad, Si4732 board, wideband LC filter) and run `bench-plan.md`: RSSI window, AGC, retune and settle time, image and spur response including the ILS band, LO current, rail current.
2. Wire the Si4732 and the attenuator control to the ESP32-C6 bring-up board (an I2C expander is needed for the attenuator pins) and compare its RSSI with a signal generator.
3. Ask the departmental ADRASEC what direction-finding kit they use and record a 121.375 MHz exercise beacon.
4. Simulate, build and tune the Yagi; measure SWR.
5. Order the batch parts in one go once decisions 1-4 are made; draw the schematic and layout in KiCad.
6. Build 2-3 prototypes, field-test bearing accuracy, then order the batch of 10-15.
