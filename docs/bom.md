# Bill of materials (current design)

Compiled 2026-12-27 from the readings listed below. This file lists only the parts of the current design. **Nothing here is bench-tested and no part has been ordered.**

> **Sourcing rule (owner, 2026-12-27): all parts are bought from China.** `bom-china.md` is the purchasing list (LCSC numbers, stock, price, and what each substitution changes) and overrides the DigiKey stock and prices in the tables below, which are kept for the part rationale and lifecycle record.

## How to read this file

- **Read dates.** Every price, stock and lead time is a snapshot. The "Read" column gives the date it was taken (all 2026): `12-13` (RF, display, audio, switch, enclosure parts) or `12-27` (ESP32-C6, battery, USB). Prices are DigiKey US in USD unless the cell says otherwise. "@10" is the 10-piece tier; DigiKey does not publish a 15-piece tier. Prices are snapshots, not quotes.
- **Lifecycle status is mostly second-hand.** The manufacturer pages for Mini-Circuits (403), ST, SiTime, Skyworks, ADI and Espressif parts could not be read (timeouts, 403, 404), or gave no positive status text. The "Active" in the Status column is therefore DigiKey's Part Status field, unless the Basis column says `FH-MFR`.
- **Basis codes.**
  - `FH-MFR`: the analyst read the status text on the manufacturer's own page, plus DigiKey.
  - `FH-DK`: the analyst read the status text, stock and price on the DigiKey page (first-hand at the distributor, second-hand for the manufacturer).
  - `SH`: second-hand. The figure was relayed by a research track or a subagent and was not re-read by the analyst.
- **UNVERIFIED** marks a claim that no source read confirms. **OPEN** marks an undecided choice.
- **Restock dates in the past.** Some readings carry an expected restock date (21 to 24 Dec 2026) that had passed by the compilation date. Their stock is unknown until re-read.
- **Rule going forward.** Before a part is chosen, record its lifecycle status, stock, lead time and source next to its price. Re-run all rows of this file before ordering the batch.

## Not covered

- Passives and generic lines (resistors, capacitors, inductor, ferrites) have no part numbers, so no status, stock or price was read. They are listed by value in section 11.
- The O-ring or gasket (NBR or EPDM, no part number), and any other seal.
- LCSC and JLCPCB listing status and Basic/Extended class of the current parts: unknown for every part.
- Mouser, Farnell, TME and LCSC stock: unread for nearly every part (the exceptions are noted per row).
- Customs, import VAT and shipping for any China-sourced order: unresolved.
- PCB and assembly cost for the 90 x 90 mm board: no figure in the sources for the current design.
- The external Li-ion charger (not part of the unit; no part chosen).

## 1. Receiver chain (R1, primary, untested)

Chain: bandpass filter, optional LNA (footprint with bypass), switched attenuator, ADE-1L+ mixer, fixed 100 MHz LO, wideband 21.5 MHz LC filter, Si4732 tuned at the IF (21.500 / 21.375 MHz).

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Mixer (chosen) | Mini-Circuits **ADE-1L+** | DigiKey "Active"; Mini-Circuits page 403, status unread | 1,741 | 18 wk | $9.27 @1; $7.575 @1000 (tape and reel) | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=ADE-1L%2B |
| Mixer, watch list (not usable now) | Mini-Circuits **ADE-1LH+** | DigiKey "Active" | 0 (500 expected 24-Dec-2026, date passed) | 18 wk | not recorded | SH, 12-13 | URL not recorded |
| Mixer, watch list (bench only) | pSemi **PE4140B-Z** | DigiKey "Active"; pSemi page "In Production" | 0 (2,999 expected 26-Jan-2027) | 16 wk | $6.85 @1; $5.272 @10 | FH-MFR, 12-13 | https://www.digikey.com/en/products/result?keywords=PE4140B-Z ; https://www.psemi.com/products/mixers/pe4140 |
| 100 MHz LO (chosen) | SiTime **SIT8008BIF11-33S-100.000000** (3.3 V, +/-20 ppm, standby pin) | DigiKey "Active"; SiTime lifecycle page 404 | 2,729 plus 53,744 factory stock | not listed | $2.55 @1; $2.212 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=SIT8008BIF11-33S-100.000000 ; datasheet https://www.sitime.com/datasheet/SiT8008 |
| Tuner, demodulator, RSSI (chosen) | Skyworks **Si4732-A10-GS** (or -GSR) | DigiKey "Active"; Skyworks lifecycle page unreadable, no end-of-life notice seen | 522 (LCSC 123, thin) | 8 wk | $4.47 @1 | SH, 12-13 | https://www.digikey.com/en/products/detail/skyworks-solutions-inc/SI4732-A10-GS/4576679 |
| Tuner (backup, needs a board respin) | Skyworks **SI4735-D60-GU** (24-SSOP, different pinout) | DigiKey "Active"; Skyworks pages 404 | 247 | 8 wk | $5.40 @1; $4.677 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/skyworks-solutions-inc/SI4735-D60-GU/2674322 |
| Log detector (RSSI source named in the design notes) | Analog Devices **AD8307ARZ** | DigiKey "Active"; ADI page timed out | 1,214 | 13 wk | $23.44 @1; $18.78 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/analog-devices-inc/AD8307ARZ/936617 |
| Log detector (alternative) | Analog Devices **AD8310ARMZ-REEL7** | DigiKey "Active" (analyst read; the reviewer could not confirm); ADI status UNREAD | **0** (1,000 expected 21-Jan-2027) | 10 wk | not recorded | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=AD8310ARMZ-REEL7 |

No part exists in the sources for: the bandpass filter or RF preselector (design item, at least 3 poles, needed because of the 2x2 spur at RF 110.75 / 110.6875 MHz inside the 108-112 MHz ILS band; spur arithmetic is not measured), the **switched attenuator** (6 steps, 15 dB), and the **wideband 21.5 MHz LC filter** (about 1-2 MHz wide, discrete LC). **No TCXO**: the LO offset is calibrated once per unit (+/-20 ppm of 100 MHz is +/-2 kHz).

Notes:
- ADE-1L+ is a single source (proprietary) and there is no in-stock backup. Buy 25 or more in one order. Price at 25 was not recorded.
- Si4732 is a single source. Buy about 25. Its AM figures come from the Si4730/31/34/35-D60 datasheet; the only Si4732-A10 document is a 2021 data short. No published AM RSSI accuracy. Cold limit: the D60 sheet is rated -20 C.
- SIT8008: standby current 2.1 uA typ / 4.3 uA max with ST = GND, so the LO needs no power switch (datasheet text). Plan 8-12 mA for the LO including the 50 ohm drive; that is the weakest number in the budget (the 100 MHz figure is a plot not read numerically; the drive cost is unverified arithmetic). Add a resistive pad and a fundamental band-pass (a 3.3 V square wave has strong 300 and 500 MHz harmonics).
- AD8307/AD8310: which receiver path uses them is not settled in the sources (R1 takes RSSI from the Si4732; the log detector is the RSSI source in the R3m fallback and bench work). The ESP32-C6 ADC arithmetic in `esp32c6-evaluation.md` assumes one.

### Optional LNA (OPEN: populate or not, decided after the bench)

The footprint has a bypass; whether to populate is decided after the bench. The need for an LNA rests on the receiver track's memory of ITU-R P.372 (UNVERIFIED).

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| LNA candidate | Qorvo **SPF5043Z** (25 mA at 3 V; 22.6 dB gain, 0.6 dB NF at 100 MHz, receiver track's datasheet read) | DigiKey "Active"; Qorvo page 429 | 24,335 | 27 wk | $5.60 @1 | SH, 12-13 | https://www.digikey.com/en/products/detail/qorvo/SPF5043Z/2708620 |
| LNA backup (UNVERIFIED at 121 MHz) | Mini-Circuits **TSY-13LNB+** (7.7 mA at 2.7 V; gain quoted only at 0.5 GHz; needs a 2.5-2.9 V LDO that no source names) | DigiKey "Active"; Mini-Circuits page 403 | 8,644 | 16 wk | $4.26 @1 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=TSY-13LNB%2B |

### Paper fallback R3m (not for the batch board)

ADE-1L+ (above), Si5351 LO (supradyne, 142.9 MHz for a 21.4 MHz IF), crystal filter, an IF amplifier (**NO part selected**), and a log detector (above). Low confidence. Parts kept only so the fallback can be built on a bench.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| LO synthesizer | Skyworks **Si5351A-B-GTR** | DigiKey "Active"; Skyworks pages 404 | **0** (2,500 expected 22-Dec-2026, date passed) | 8 wk | $1.826 @10; $1.27455 @2500 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=Si5351A-B-GTR |
| IF crystal filter (chosen) | ECS **ECS-96SMF21A15** (21.4 MHz, 15 kHz, 2 dB, 1.5 kohm termination) | DigiKey "Active"; no manufacturer status exists on the ECS family page | 1,240 | 24 wk | $5.91 @1; $4.82 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/ecs-inc/ECS-96SMF21A15/274089 |
| IF crystal filter (wider) | ECS **ECS-96SMF21A30** (30 kHz) | DigiKey "Active" (search-results page only) | 2,863 | 27 wk | $4.89 @1; $3.988 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=ECS-96SMF21A30 |

## 2. MCU module

Chip facts (datasheet v1.6, errata v1.3; second-hand, nothing measured): 3.0-3.6 V supply; no hardware FPU, no DAC; ADC1 only, 12-bit, up to 7 channels, calibrated total error up to +/-40 mV at the 3.3 V range; 14-19 mA at 80 MHz with the radio never started; CPU-863 (misaligned memory access) affects v0.2 and v0.1 and v0.0.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Batch module (chosen) | Espressif **ESP32-C6-MINI-1-N4** (PCB antenna, 4 MB, -40 to 85 C) | DigiKey "Active" | 212 | 8 wk | $4.53 @1; $3.92 @10; $3.71 @25 | SH, 12-27 | DigiKey page URL not recorded; datasheet https://www.espressif.com/sites/default/files/documentation/esp32-c6-mini-1_mini-1u_datasheet_en.pdf |
| Batch module (same, 105 C rating) | Espressif **ESP32-C6-MINI-1-H4** | DigiKey "Active" (search-results page) | 955 | 8 wk | $4.65 @1; $4.02 @10; $3.80 @25 | SH, 12-27 | same datasheet; DigiKey URL not recorded |
| Backup (larger; confirm its footprint first) | Espressif **ESP32-C6-WROOM-1-N4** | DigiKey "Active" | 2,908 | 8 wk | $5.10 @1; $4.41 @10; $4.17 @25 | SH, 12-27 | DigiKey URL not recorded; chip datasheet https://www.espressif.com/sites/default/files/documentation/esp32-c6_datasheet_en.pdf |
| Prototype board | Waveshare **ESP32-C6-LCD-1.3** (ESP32-C6FH4 rev v0.2, 4 MB, 240 x 240 ST7789V2 IPS TFT mounted) | owner's own board; no lifecycle, stock or price recorded | | | | n/a | https://docs.waveshare.com/ESP32-C6-LCD-1.3 |

Notes:
- Buy about 20 modules. MINI-1-N4 stock (212) covers that but is thin. Mouser, TME and LCSC were not readable, so there is no second distributor and no JLCPCB library status.
- Espressif's pages show no NRND or end-of-life text and no positive "mass production" text either. The longevity page says "ESP32-C6: At Least 12 Years" from 2023-01-01. Treat the manufacturer status as unconfirmed.
- Modules are pre-certified (CE, FCC for the radio). Regulatory status of the assembled receive-only product is unresolved.
- The prototype flashes over the dev board's own USB-C.

## 3. Display (colour TFT, panel being selected)

The owner requires a colour display for the product (orange banner for a real search, green for an exercise). The prototype uses the dev board's 1.3 in IPS ST7789V2 240 x 240 panel, which Waveshare does not sell on its own as far as could be verified. The product panel is being researched; **no price is included for it or for its connector until it is chosen.** The Sharp LS013B7DH03 memory LCD (monochrome) and its Panasonic AYF531035 connector are no longer in the design.

**Baseline candidate (research agent, 2026-12-27; second-hand: datasheets read by an agent, not by me):** Newhaven **NHD-1.5-240240AF-CSXP**, 1.5 in 240 x 240 IPS, ST7789VI, 4-wire SPI, VDD 3.3 V, backlight 100 mA typ (83-120 mA at about 3.0 V, needs a constant-current driver with PWM), 1200 cd/m2 with anti-glare polariser, -20 to +70 C, 28-pin 0.5 mm FFC. DigiKey "Active", 174 in stock, 18 wk lead, $10.25 @1, $9.824 @5 (no 15-piece tier; re-read stock and price before ordering). Datasheet https://newhavendisplay.com/content/specs/NHD-1.5-240240AF-CSXP.pdf.
Connector: Molex **5051102891** (28-pos 0.5 mm FFC, bottom contact, flip lock), the part Newhaven recommends; DigiKey "Active", 19,722 in stock, 11 wk, $1.71 @1, $1.455 @10 (its datasheet was not read; confirm the tail's contact side on the drawing).
Backup: Newhaven NHD-2.4-240320AF-CSXP (2.4 in, 40-pin, separate VDDI, 160 mA backlight), 917 in stock, $13.94 @1. The dev-board look-alikes (Adafruit 4313, Waveshare 15867) are bench-only: no sunlight or temperature rating. No colour reflective or transflective option at 1.3-2.0 in was found.
Wiring: set IM0/IM1/IM2 = 0/1/1 for 4-wire SPI; the MCU drives SCL (pin 11), SDA (14), D/C (12), CS (10) and RESX (9). How to terminate RDX, DB0-DB7, TE and SDO in SPI mode is **unverified** (read the ST7789 datasheet first). ESP-IDF v5.5.7 has `esp_lcd_new_panel_st7789`, already used by the bring-up; Newhaven's init (MADCTL 0x88, COLMOD 0x55, gamma, INVON) goes through `esp_lcd_panel_io_tx_param`, with BGR order and a possible row gap, **unverified on this panel**.
Mounting: clear PC or acrylic window in the shell, panel on a foam or gasket frame touching only the border outside the 27.72 mm active area, window sealed with an adhesive gasket or O-ring, FFC bend area kept clear; no chloroprene or oxime silicone near the polariser. No window or gasket part has been verified.
The price of the panel and connector is still excluded from the roll-up until the owner confirms the 1.5 in choice.

Bench items: readability in direct sun, cold behaviour at the panel's rated minimum (check its datasheet), current with the backlight at full and dimmed brightness, and that the 3.3 V rail suits the panel's supply and logic levels.

## 4. Audio amplifier and speaker

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Class-D amplifier (chosen; no backup chosen) | Diodes Inc. **PAM8302AASCR** (MSOP-8, 2.0-5.5 V, SHDN pin, 4 mA no-load) | DigiKey "Active"; Diodes page unread | 60,182 (LCSC C113367: 15,940) | 28 wk | $0.31 @10 (LCSC, USD); DigiKey price not recorded | SH, 12-13 | datasheet https://www.diodes.com/assets/Datasheets/PAM8302A.pdf ; DigiKey URL not recorded |

Drive SHDN from the MCU to avoid the idle drain. Firmware caps the sustained tone at about 50 mW rms into the speaker (the project's own limit, not measured).

**Speaker is OPEN.** IP67 speakers respond from about 680 Hz (resonance 850 Hz) while the ELT sweep runs 300-1600 Hz (secondary source) and the firmware tone mapping 300-2000 Hz, so low-frequency response conflicts with waterproofing. Decide after a bench listen test through each speaker in the real cavity at 5-50 mW, then spray-test the assembled case.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Candidate A (IP67) | Same Sky **CMS-405-158N-67** (40 mm, 8 ohm, 5.6 mm tall, 680 Hz-20 kHz, IP67 as listed by DigiKey, -20 to +60 C) | DigiKey "Active"; Same Sky page unread | 553 | 18 wk | $4.52 @1; $3.452 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=CMS-405-158N-67 |
| Candidate B (low frequency) | PUI Audio **AS04008PS-4W-WR-R** (4 W, 8 ohm, oval, "Water Resistant", no IP number) | DigiKey "Active" | 3,432 | 28 wk | $7.50 @1; $5.753 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=AS04008PS-4W-WR-R |
| Backup to A | Same Sky **CMS-3060-128SP-67** (30 mm, IP67, 8 ohm; fit in the case not checked) | DigiKey "Active" | 703 | 17 wk | $2.907 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=CMS-3060-128SP-67 |

Same Sky CMS0201KLX shows 0 stock (1,000 expected 19-Apr-2027) and is not usable. The 380 Hz-20 kHz range and the water claim for candidate B come from the proposal and are UNVERIFIED. The IP67 rating covers the component, not the printed case. No sealed headphone jack was found, so there is none.

## 5. Channel switch, buttons, vent

Both switch throws go to separate MCU inputs (common to GND); both open or both low reads Unknown. The IP rating covers the component only, never the printed case. No manufacturer page was read for Knitter, E-Switch, MEC or Jacob.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Channel switch (chosen; IP rating OPEN) | Knitter-Switch **MTE 106 D** (M6 panel mount). IP67 and SPDT ON-ON are the proposal's claims, **UNVERIFIED**; the contact form is needed before the footprint is fixed | DigiKey "Active"; the manufacturer discontinuation list names only the -WW variant (MTE 106 D-WW), not this part | 398 | 10 wk | $7.213 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/knitter-switch/MTE-106-D/15296428 |
| Channel switch (backup) | E-Switch **200AWMSP1T1A1M2QE** (PCB mount; DigiKey page shows IP67 and SPDT) | DigiKey "Active"; e-switch.com 403 | 379 | 12 wk | $3.893 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=200AWMSP1T1A1M2QE |
| Channel switch (second backup) | Knitter-Switch **TST 1 D** (PCB mount; IP67 and SPDT UNVERIFIED) | DigiKey DE "Active"; not on the manufacturer's discontinuation list | 387 (DigiKey DE) | 10 wk | EUR 2.929 @10 (EUR, digikey.de) | FH-DK, 12-13 | https://www.digikey.de/en/products/detail/knitter-switch/TST-1-D/15296346 |
| Buttons, 3 per unit (chosen) | MEC **3FTH9** (tactile SPST-NO 0.05 A 24 V, IP67 on DigiKey) under a printed boot | DigiKey "Active"; no discontinuation text on DigiKey or TME | DigiKey 6,371; TME 5,338 | 20 wk | $2.934 @10 (DigiKey); $2.41 @1 (TME) | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/mec-switches/3FTH9/4376513 ; https://www.tme.eu/en/details/mec3fth9/microswitches-tact/mec/3fth9/ |
| Buttons (backup) | MEC **5GSH935** (SMD, IP67 on DigiKey) | DigiKey "Active" | 6,744 | 20 wk | $2.809 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/mec-switches/5GSH935/5804060 |
| Vent (chosen; no backup) | Jacob **JDAE12PA/SW** (M12x1.5 vent element; IP66/IP68 per DigiKey only, the IP69 and PES-membrane claims are not confirmed, Jacob site 404) | DigiKey "Active" (2291-JDAE12PA/SW-ND) | 9,879 | 12 wk | $2.856 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/result?keywords=2291-JDAE12PA%2FSW-ND |

Notes:
- The "Multimec 3F" series name for the 3FTH9 is not verified; mecswitches.com was unreachable.
- Check the vent's M12x1.5 thread and 12 mm hole against its datasheet. The matching locknut Jacob 50.212 PA/SW is USD 0.25 (DigiKey related items; not otherwise checked).

## 6. Antenna connector, cap and antenna

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| BNC panel jack (chosen) | Amphenol RF **112575** (bulkhead, rear-side nut; DigiKey lists no IP rating, so watertightness is UNVERIFIED) | DigiKey "Active" (ACX1836-ND); Amphenol page unread | 3,268 | 12 wk | $2.344 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/amphenol-rf/112575/2627850 |
| BNC panel jack (backup) | Amphenol RF **112424** (solder cup, bulkhead; no IP rating listed) | DigiKey "Active" | 463 | 12 wk | $3.067 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/amphenol-rf/112424/1011723 |
| BNC dust cap (candidate; IP rating and finish not listed) | Pomona **3839** (brass, silver) | DigiKey "Active", not a marketplace listing; Pomona site unread | 246 | 2 wk | $6.17 @1 (bulk) | SH, 12-13 | https://www.digikey.com/en/products/detail/pomona-electronics/3839/736704 |

- **Gasket or O-ring at the BNC wall: no part number.** No IP-rated BNC was found.
- **Antenna: external 3-element Yagi, DIY, no part number.** Starting dimensions from the public VK3YNG manual (p.17, 10 mm aluminium tube): elements 1237 / 1178 / 1118 mm (reflector / driven / director), spacing 373 mm, boom about 0.75 m. A tape-measure version must be re-tuned. Must be tuned by simulation or SWR / RSSI-peak measurement. Cost about EUR 15-35 is an UNVERIFIED estimate.
- **Feed coax, its BNC plug and the balun: OPEN.** The manual's design uses RG174 with an 815 mm balun; no part number, supplier, price or lifecycle status is chosen.
- No commercial 121.5 MHz handheld Yagi was verified.

## 7. Power converter

The converter regulates 3.3 V from the cell. Set the TPS63900 input current limit to unlimited.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Buck-boost (chosen) | TI **TPS63900DSKR** (WSON-10; 1.8-5.5 V in, 75 nA Iq) | ti.com "ACTIVE"; DigiKey "Active" | 2,769 | 26 wk | $2.463 @10 | FH-MFR, 12-13 | https://www.ti.com/product/TPS63900 ; https://www.digikey.com/en/products/result?keywords=TPS63900DSKR |
| Buck-boost (backup; documented load disconnect, Iq 11 uA) | TI **TPS63802DLAR** | ti.com "ACTIVE"; DigiKey "Active" | 12,355 | 26 wk | $2.549 @10 | FH-MFR, 12-13 | https://www.ti.com/product/TPS63802 ; https://www.digikey.com/en/products/result?keywords=TPS63802DLAR |
| Optional load switch for the LNA / Si4732 rail | TI **TPS22917DBVR** (only if the TPS63900 shutdown-state test shows it is needed; enable polarity UNVERIFIED) | ti.com "ACTIVE"; DigiKey "Active" | 111,982 | 26 wk | $0.407 @10 | FH-MFR, 12-13 | https://www.ti.com/product/TPS22917 ; https://www.digikey.com/en/products/result?keywords=TPS22917DBVR |

- UNVERIFIED: whether the TPS63900 output disconnects with EN low (no load-disconnect statement found). Bench items: restart behaviour on a low cell at 0 C and -20 C, burst-mode ripple and harmonics near 21.5, 100 and 121.5 MHz, real efficiency from the backlight-off rail current (about 65 mA modelled) to full brightness (about 200 mA), plus an electronic-load sweep from 30 mA.
- Inductor 2.2 uH and capacitors 10 uF in / 22 uF out (TI typical application): values only, no part numbers.
- TI pages show no stock; Mouser and Farnell timed out; TME and LCSC unread.

## 8. Battery cell and holder

One protected 18650, charged at home in an external charger. Cell protection: overcharge 4.30 V, over-discharge detect 2.50 V (release 2.90 V). The converter keeps regulating to about 1.65 V, so firmware shuts down near 3.0 V. Battery level: 2 x 470 kohm divider plus 100 nF (PROVISIONAL, the ADC source-impedance fit is unchecked). The sealed battery door is a gasketed printed door over an open holder.

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Cell (chosen) | Jauch **LI18650JLS HB 3.35AH PROTECTED** (3,250 mAh min / 3,350 typ, about 50 g, up to 19 x 70.5 mm) | DigiKey "Active" | 1,429 | 28 wk | $15.95 @1; $13.26 @10; $11.35 @70 | SH, 12-27 | https://www.digikey.com/en/products/detail/jauch-quartz/LI18650JLS-HB-3-35AH-PROTECTED/16837989 |
| Cell (backup; pouch 950 mAh, protection and JST lead; under 5 h at full backlight by scaling the model, so only with a dimmed backlight) | Jauch **LP523450JU+PCM+JST PHR-3 70MM** | DigiKey "Active" | 413 | 28 wk | $11.71 @1; $9.74 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/jauch-quartz/LP523450JU-PCM-JST-PHR-3-70MM/21765433 |
| Cell (pouch with more margin, 2,000 mAh) | Adafruit **2011** | DigiKey "Active"; adafruit.com shows out of stock | 7,204 | 18 wk | $12.50 @1 | SH, 12-27 | DigiKey URL not recorded |
| Holder (chosen; open, not sealed) | MPD **BH-18650-PC-E** (PCB mount, polypropylene UL94V-0) | DigiKey "Active" | 990 plus 4,000 factory | 20 wk | $2.50 @1; $2.07 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/mpd-memory-protection-devices/BH-18650-PC-E/30522827 |
| Holder (backup, wired) | MPD **BH-18650-W** | DigiKey "Active" | 2,691 plus 500 factory | 20 wk | $3.64 @1; $3.02 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/mpd-memory-protection-devices/BH-18650-W/3029217 |

Notes:
- UNVERIFIED: that the 70.5 mm protected cell fits the BH-18650-PC-E (internal length and contact travel not read). Check before ordering. No sealed or screw-cap 18650 holder was found.
- UN 38.3 and IEC 62133-2 "YES" are Jauch's claims, no certificates seen. Delivery state of charge is 30 % maximum. DigiKey: "Air shipments of this product are unavailable" (ground only).
- Home-charger limits from the datasheet: 0-45 C; at most 335 mA at 0-10 C and 670 mA at 10-20 C.
- Price at 15 pieces is not published. Use the 10-piece tier, or the 70-piece tier if buying cells for units plus spares.

## 9. USB-C port and ESD

Data-only USB-C inside the battery compartment (under the gasketed door): D+/D- to GPIO13/GPIO12 through 22/33 ohm series footprints (plus unpopulated capacitor footprints), 2 x 5.1 kohm CC resistors, VBUS not connected, BOOT (GPIO9) and reset pads reachable. UNVERIFIED: that enumeration works with VBUS unwired (an inference, bench-confirm).

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| USB-C 2.0 receptacle (chosen) | GCT **USB4105-GF-A** (SMD plus through-hole tabs, no IP) | DigiKey "Active" | 275,480 | 7 wk | $0.80 @1; $0.676 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/gct/USB4105-GF-A/11198441 |
| ESD (chosen) | ST **USBLC6-2SC6** (2-channel, SOT-23-6) | DigiKey "Active"; ST page unread | 53,239 | 25 wk | $0.61 @1; $0.374 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/stmicroelectronics/USBLC6-2SC6/1040559 |
| ESD (backup) | TI **TPD4E05U06DQAR** (4-channel, 10-USON) | DigiKey "Active" | 578,235 | 26 wk | $0.86 @1; $0.531 @10 | SH, 12-27 | https://www.digikey.com/en/products/detail/texas-instruments/TPD4E05U06DQAR/3996774 |

Open (in `usb-port.md`): connector cheap under the door (recommended) versus IP67 (GCT **USB4730-GF-A**, 9,729 in stock, 8 wk, $1.76 @1 / $1.499 @10, "Gasket not Included"; Amphenol LTW **UC-00PFFT-QF7001**, 7,708, 15 wk, $2.68 @1 / $2.277 @10; both DigiKey "Active", SH, 12-27, datasheets not read). VBUS power-OR (flash with no cell): recommended **no**; the only part considered is TI **LM66100DCKR** (need 2; DigiKey "Active", 28,719, 26 wk, $0.41 @1 / $0.284 @10, SH, 12-27, https://www.digikey.com/en/products/detail/texas-instruments/LM66100DCKR/10273183). A single diode from VBUS to the cell would charge it and is unsafe. No USB-C sealing cap was found. LCSC/JLCPCB availability of these parts is unknown.

## 10. Enclosure

| Role | Part | Status as read | Stock | Lead | Price | Basis, Read | Source |
|---|---|---|---|---|---|---|---|
| Enclosure (chosen route) | 3D-printed shell, up to 100 x 100 mm, O-ring door (NBR or EPDM, no chloroprene or oxime-cure silicone near the LCD polarizer); service JLC3DP or own FDM (PETG/ASA) | no part number | n/a | n/a | **no quote**: start prices only (JLC3DP MJF PA12 "From $1.00", SLA "From $0.30", FDM "From $1.00"); placeholder EUR 3-15 per case, UNVERIFIED | n/a, 12-13 | https://jlc3dp.com/ |
| Sealed prototype reference only | Hammond **1554MPB1** (88.9 x 88.9 x 60.96 mm, IP66, polycarbonate) | DigiKey "Active"; Hammond datasheet 403 | 70 plus 727 factory | 4 wk | $19.487 @10 | FH-DK, 12-13 | https://www.digikey.com/en/products/detail/hammond-manufacturing/1554MPB1/2359584 |

- No verified catalogue case is both 100 x 100 mm or smaller and large enough for the 90 x 90 mm PCB; the 1554MPB1 would force a PCB of about 75 mm. Buy 1-2 and measure the inside before any PCB order.
- No IP rating of the printed case is verified. Seal points to test: door O-ring, BNC, display window, speaker, vent, lid seam, switch, buttons. Spray-test a printed door.
- The PCB is 90 x 90 mm, RF block in a shield can near the BNC (no shield-can part), battery holder on the back.

## 11. Passives and items without a part number

Values only. No part number, status, stock or price was read for any of them.

- Battery divider: 2 x 470 kohm and 100 nF (provisional).
- USB: 22 or 33 ohm series resistors (2), unpopulated capacitor footprints, 2 x 5.1 kohm CC resistors.
- TPS63900: 2.2 uH inductor, 10 uF input and 22 uF output capacitors; about 100 uF local to the audio amp (value UNVERIFIED, tune on the bench).
- Tone: PWM from the ESP32-C6 plus an RC filter (no DAC); PAM8302A input and bypass network.
- LO: resistive pad and fundamental band-pass after the SIT8008.
- Receiver: bandpass filter, switched attenuator, 21.5 MHz LC filter, shield can (no parts selected).
- BNC gasket, door O-ring, switch and button boots (no part numbers).

## 12. Per-unit cost roll-up (INCOMPLETE)

Sum of the prices in the tables above for one unit, USD, arithmetic only. It mixes tiers because the sources have no uniform tier: the 10-piece price where one was read, the 1-piece price for ADE-1L+, Si4732 and the BNC cap, the LCSC 10-piece price for the PAM8302A. A 15-unit batch gets different tiers (not read). Excludes, because no price is in the sources: passives and inductor, PCB and assembly, enclosure and O-ring, antenna and coax, attenuator, bandpass and LC filters, shield can, the optional LNA (SPF5043Z, $5.60 @1 if populated), vent locknut ($0.25), the external charger, the Waveshare prototype board, spare parts, shipping, customs and VAT.

| Item | USD |
|---|---|
| ESP32-C6-MINI-1-N4 @10 | 3.92 |
| ADE-1L+ @1 | 9.27 |
| SIT8008BIF11-33S-100.000000 @10 | 2.212 |
| Si4732-A10-GS @1 | 4.47 |
| PAM8302AASCR (LCSC @10) | 0.31 |
| TPS63900DSKR @10 | 2.463 |
| MTE 106 D @10 | 7.213 |
| MEC 3FTH9 x 3 @10 (3 x 2.934) | 8.802 |
| BNC 112575 @10 | 2.344 |
| BNC cap Pomona 3839 @1 | 6.17 |
| Vent JDAE12PA/SW @10 | 2.856 |
| Cell LI18650JLS @10 | 13.26 |
| Holder BH-18650-PC-E @10 | 2.07 |
| USB4105-GF-A + USBLC6-2SC6 @10 | 1.05 |
| **Subtotal without display and speaker** | **66.41** |
| Speaker (OPEN): CMS-405-158N-67 @10 / AS04008PS-4W-WR-R @10 | 3.452 / 5.753 |
| Display and its connector | not priced until the panel is chosen |
| **Total of priced rows (no display)** | **69.86 with CMS-405-158N-67; 72.16 with AS04008PS-4W-WR-R** |

This is a lower bound, not a budget: it leaves out every item in the exclusion list above.
