# Design reassessment after the lifecycle audit (2026-12-13)

> **Superseded in part (2026-12-27):** the owner now requires only 4-5 h of consecutive sniffing and says power consumption is no longer a big deal. Decisions in this document that were driven by battery life (the 24 h proposal, the no-LNA default, the low-power MCU preference, the rejection of the R3m superhet on current) are open again. See `architecture.md` and `power-budget.md`.

Trigger: the owner asked to reassess everything after the parts audit and to lifecycle-check every part pulled in. Method: five independent tracks (receiver, MCU and digital, power, UI and mechanical,
document consistency), a lifecycle and stock check of the 42 newly proposed parts, then an adversarial reviewer who tried to refute each change and produced the final table below.

**Battery numbers:** the hours quoted below (35-39 h, 21-25 h, 3 x AA 30-37 h, AAA 18 h) come from the reviewer's own runs with slightly different loads. **`tools/power_budget.py` is the single source of truth for this repo** (no LNA 37.9-50.5 h on 2 x AA at LO 12-3 mA; SPF5043Z at 3 V 22.4-26.3 h; R3m 22.2-26.5 h; see `power-budget.md`).

**Read this first.** Nothing here is bench-measured. Statuses, stock, lead times and prices are DigiKey (and some TME) snapshots read on 2026-12-13. Several manufacturer pages could not be read (Mini-Circuits 403, ST, SiTime,
Skyworks and Analog Devices timeouts or 404), so many "Active" statuses are second-hand from DigiKey and are marked so. Datasheet figures quoted by a track that the reviewer could not re-open are labelled as the track's read.

## Headline changes

Adversarial merge of five tracks plus LIFE results, snapshot 2026-12-13. Nothing is bench-measured. I re-ran tools/power_budget.py and pdftotext on the SiT8008 datasheet, and re-read three DigiKey pages (STM32U073KCU6, SIT8008BIF11-33S-100.000000). The ST product page timed out and the Mini-Circuits PDFs returned 403, so I did not retry them.

Main outcomes:
1. Keep R1 (ADE-1L+ down-converter, fixed 100 MHz LO, Si4732) as primary. Drop R2 (the SN74CB3Q3253 low-IF chain, 2.3-3.6 V supply). Treat R3m as a paper fallback only: it has no IF-amplifier part, and Si5351/AD8310 stock is 0.
2. Default the LNA to unpopulated. SPF5043Z is 46 mA at 5 V but 25 mA at 3 V per the receiver track's datasheet read, so the power track's 46 mA at 3.3 V (18.7 h) is overstated. My model gives about 21-25 h on 2xAA with an SPF5043Z, which still misses 24 h with margin.
3. TSY-13LNB+ has no verified datasheet figures at 121 MHz (the receiver track quoted gain only at 0.5 GHz) and needs an unnamed 2.7 V LDO. SPF5043Z is the only LNA with datasheet numbers at 100 MHz.
4. New finding: the R1 2x2 mixer spur (2RF - 2LO = IF) falls at RF = 110.75 MHz for channel 121.500 and 110.6875 MHz for 121.375. That is inside the 108-112 MHz ILS localizer band (Wikipedia, ILS). The 3x3 spur is at 107.17 MHz and the 4x4 at 105.4 MHz, both near the FM broadcast band edge. No track computed this. The preselector needs at least 3 poles and a bench test with an ILS-frequency generator.
5. LO current is the weakest number in the budget. Tracks use 3, 4.5, 5.5 and 8 mA. SiT8008 datasheet: 3.8 mA typ and 4.5 mA max at 20 MHz. Figure 7 is a plot I could not read numerically. A +3 dBm drive into 50 ohm from a 3.3 V CMOS output adds roughly 7 mA by my arithmetic (unverified). The planning figure should be 8-12 mA total. That gives 35-39 h on 2xAA with no LNA (repo model, 85% converter efficiency).
6. MCU: STM32U073KCU6 is Active at DigiKey with 5,956 in stock, but ST's own status is unread and pin-compatibility with the U083 is a track claim not independently confirmed. Buy the whole batch plus spares in one order because of the 52-week lead time. STM32U031K8U6 is the same-footprint backup, with 278 in stock at TME as well as 9,620 at DigiKey.
7. Several mechanical or sourcing picks fail the owner's rules. The Telegartner BNC cap is a marketplace listing. SIT8008BI-73-33E is wrong for the job: ±50 ppm, output-enable pin whose disable current is 4.2 mA max, and factory-only stock. The Hammond cases do not fit the 90 mm PCB. Jacob IP69 is unconfirmed (DigiKey shows IP66/IP68). Several prices in the tracks are EUR figures that LIFE could not reproduce.
8. Biggest open items: speaker low-frequency response versus the 300-1600 Hz ELT sweep, the sealed BNC, the enclosure route, and the cold limits (display -20 C, IP67 speaker -20 C, Si4732 D60 sheet -20 C).

## Final design (reviewer's table)

### R1 mixer (down-converter)

- **Choice:** Mini-Circuits ADE-1L+ (Level 3, +3 dBm LO, 2-500 MHz). The datasheet figures are the receiver track's read, because I got 403 on minicircuits.com.
- **Backup:** None in stock. ADE-1LH+ has 0 stock (500 expected 24-Dec-2026). PE4140B-Z has 0 stock (2,999 expected 26-Jan-2027) and its LO drive is unread (datasheet 404). Buy spares of the ADE-1L+ now.
- **Lifecycle:** DigiKey 'Active' (https://www.digikey.com/en/products/result?keywords=ADE-1L%2B). Mini-Circuits' own lifecycle statement is UNREAD (403).
- **Stock / lead time:** DigiKey 1,741, $9.27 at 1, lead time 18 weeks (LIFE). Other distributors not read. Single-source (proprietary).
- **Confidence:** Medium. Strong on availability, medium on suitability.
- **Bench test:** Measure conversion loss at 100 MHz LO and +3 dBm. Measure LO-to-RF leakage. Measure the 2x2 spur at RF 110.75 / 110.6875 MHz (ILS localizer band, https://en.wikipedia.org/wiki/Instrument_landing_system), 3x3 at 107.17 MHz, 4x4 at 105.4 MHz, and the image at 78.5 MHz. Add a RF preselector with at least 3 poles. Not measured and not in any track.

### R1 100 MHz LO

- **Choice:** SiTime SIT8008BIF11-33S-100.000000 (3.3 V, ±20 ppm, standby pin, 2.5x2.0 mm). Add a resistive pad plus a fundamental band-pass (a 3.3 V square wave has strong 300 and 500 MHz harmonics that sit on mil UHF-air and other bands).
- **Backup:** None verified. The SIT8008BI-73-33E variant is rejected (±50 ppm, OE pin, factory-only stock). Si5351 at 100 MHz is possible but costs 22 mA core.
- **Lifecycle:** DigiKey 'Active' (re-read by me, https://www.digikey.com/en/products/result?keywords=SIT8008BIF11-33S-100.000000). SiTime's own lifecycle page returned 404, so only DigiKey status is confirmed.
- **Stock / lead time:** DigiKey 2,729 in stock plus 53,744 factory stock (re-read by me). $2.212 at 10. Lead time not listed.
- **Confidence:** Medium. The LO current is the weak number: I planned 8-12 mA total including the 50-ohm drive (my arithmetic, unverified).
- **Bench test:** Measure Idd at 100 MHz with the real pad and mixer (datasheet only gives 3.8 mA typ at 20 MHz, plot not read numerically). Measure the LO level at the mixer. Measure harmonic leakage. Measure standby resume time (datasheet text says about 5 ms). Measure the per-unit frequency offset (±20 ppm is ±2 kHz) and store it in firmware.

### R1 tuner / demodulator / RSSI

- **Choice:** Skyworks Si4732-A10-GS (or -GSR). IF 21.5 / 21.375 MHz, which stays under the AN332 AM_TUNE_FREQ ceiling of 23 MHz. SW AFC properties as mitigation. Buy about 25.
- **Backup:** SI4735-D60-GU (24-SSOP, different pinout, needs a board respin). TEF6686AHN is not a verified substitute (21 MHz AM range unconfirmed).
- **Lifecycle:** DigiKey 'Active' per the receiver track and the repo audit (https://www.digikey.com/en/products/detail/skyworks-solutions-inc/SI4732-A10-GS/4576679). Skyworks lifecycle lookup unreadable. No end-of-life notice seen. SI4735-D60-GU Active (LIFE, DigiKey), 247 in stock, 8 weeks.
- **Stock / lead time:** DigiKey 522 in stock, 8 weeks, $4.47 at 1. LCSC 123 pcs (repo, thin). Single-source.
- **Confidence:** Medium-low. The only Si4732-A10 document is a 2021 data short. AM numbers (15.4 mA, 25 uV, 300 mVrms, 6 kHz widest filter) come from the Si4730/31/34/35-D60 datasheet. There is no published AM RSSI accuracy.
- **Bench test:** A1-A5 of docs/bench-plan.md. Two-signal blocker test with the real ADE-1L+ front end: RSSI window of at least 35 dB, AGC index with a blocker, AFC pull-in against ±6 kHz ELT drift plus ±2 kHz LO error, IF feedthrough at 21.5 MHz (13 m broadcast band: unverified claim carried from the repo). Measure the real Si4732 AM current at 3.3 V.

### LNA

- **Choice:** Default: unpopulated, for prototype 1. Footprint with bypass for a populate-on-demand option.
- **Backup:** If a bench result shows an LNA is needed: SPF5043Z (Qorvo, 25 mA at 3 V, 22.6 dB gain and 0.6 dB NF at 100 MHz per the receiver track's datasheet read). TSY-13LNB+ only if its 121 MHz performance is confirmed and a 2.7 V supply part is chosen (not named, not lifecycle-checked).
- **Lifecycle:** SPF5043Z DigiKey 'Active' (https://www.digikey.com/en/products/detail/qorvo/SPF5043Z/2708620). TSY-13LNB+ DigiKey 'Active' (LIFE). Qorvo and Mini-Circuits pages not readable (429, 403).
- **Stock / lead time:** SPF5043Z: 24,335 in stock, 27 weeks, $5.60 at 1. TSY-13LNB+: 8,644 in stock, 16 weeks, $4.26 at 1.
- **Confidence:** Low. Whether an LNA is needed at all rests on the receiver track's memory of ITU-R P.372 (unverified).
- **Bench test:** Compare Si4732 sensitivity with no LNA, with the LNA bypassed, and with it enabled, using a Yagi on a rural site. Measure SPF5043Z current at 3.3 V. Measure whether the LNA hurts overload from airband traffic.

### R1 IF filter

- **Choice:** Wideband LC filter at 21.5 MHz, about 1-2 MHz wide (a design item, no part). A fixed crystal filter does not fit R1 because the two channels sit 125 kHz apart with a fixed LO.
- **Backup:** R3m crystal filter (see the next row).
- **Lifecycle:** Not applicable (discrete LC).
- **Stock / lead time:** Not applicable.
- **Confidence:** Low. R1's narrow selectivity relies entirely on the Si4732's 6 kHz filter.
- **Bench test:** Reject the image at 78.5 MHz and check the blocker response of the whole chain.

### Fallback receiver R3m (paper design)

- **Choice:** Not for the batch board. If R1 fails the A-series bench tests: ADE-1L+, Si5351A-B-GTR at LO 142.9 MHz / 142.775 MHz (supradyne, IF 21.4 MHz, divide-by-6, VCO 857.4 MHz), ECS-96SMF21A15, an IF amplifier (NO part selected), and a log detector AD8310 or AD8307. Needs 22-27 h on 2xAA by my recompute.
- **Backup:** AD8307ARZ for the AD8310. ECS-96SMF21A30 (30 kHz, wider). AD607ARSZ + ECS-10.7-15A as a second bench option (ADI status page unread, datasheet Rev C 2002).
- **Lifecycle:** All DigiKey 'Active' per LIFE: ECS-96SMF21A15 (https://www.digikey.com/en/products/detail/ecs-inc/ECS-96SMF21A15/274089), ECS-96SMF21A30, ECS-10.7-15A, AD607ARSZ, AD8307ARZ, Si5351A-B-GTR. ADI pages timed out and Skyworks pages 404, so manufacturer status is UNREAD for AD8310, AD8307, AD607 and Si5351.
- **Stock / lead time:** ECS-96SMF21A15 1,240 (24 wk), A30 2,863 (27 wk), ECS-10.7-15A 1,831 (25 wk), AD8307ARZ 1,214 (13 wk), AD607ARSZ 1,758 (10 wk). Si5351A-B-GTR 0 in stock, 2,500 expected 22-Dec-2026, 8 wk. AD8310ARMZ-REEL7 0 in stock, 1,000 expected 21-Jan-2027, 10 wk.
- **Confidence:** Low for building it from this list: the IF amplifier is unnamed, and the 1.5 kohm filter termination (ECS datasheet, per LIFE) needs a matching network.
- **Bench test:** Si5351 current with one output at 143 MHz (datasheet only specifies output current at up to 100 MHz). Si5351 LO level into the ADE-1L+. Spur survey at the three half-IF frequencies (130.5, 132.2, 136.5 MHz high-side). Adjacent-channel rejection of the 15 kHz filter (ECS datasheet gives 18 dB at ±25 kHz only).

### MCU

- **Choice:** STM32U073KCU6 (UFQFPN32 5x5, 256 KB flash, 40 KB SRAM, 12-bit DAC). Order the whole batch plus spares (about 30) in one go. The U083 is not buyable.
- **Backup:** STM32U031K8U6 (same footprint, 64 KB / 12 KB, no firmware sizing yet). Re-spin options: Renesas R7FA2L1AB2DFL#AA0 (LQFP48, Active, 2,204 in stock, 18 weeks) and MSPM0L1306SRHBR (4 KB SRAM, no DAC). STM32L412K8U6 is NOT a fallback (0 stock, 52 weeks).
- **Lifecycle:** STM32U073KCU6: DigiKey 'Active' (re-read by me). ST's own status UNREAD (page timed out), so manufacturer status is unconfirmed. STM32U031K8U6: DigiKey 'Active' (LIFE), ST status unread. R7FA2L1AB2DFL#AA0: Renesas page 'Active', longevity until 2037 (https://www.renesas.com/en/products/ra2l1). MSPM0L1306: TI page 'ACTIVE'.
- **Stock / lead time:** U073KCU6: DigiKey 5,956, 52 wk, $3.117 at 10; TME 0. U031K8U6: DigiKey 9,620 (2.047 at 10), TME 278 (1.87 at 10+), 52 wk. RA2L1: DigiKey 2,204, 18 wk. Mouser, Farnell and LCSC unread for all.
- **Confidence:** Medium. Availability is good, lifecycle at ST is unconfirmed, pin parity with the U083 is a track claim, and 52-week lead times mean no second order.
- **Bench test:** Firmware size estimate (U031 versus U073). The core uses float and std::exp on a Cortex-M0+ without an FPU; run time at 8 MHz is unchecked (docs track). Measure real sleep current with the full rail connected.

### Power converter and rail

- **Choice:** TPS63900DSKR buck-boost, input current limit unlimited. Optional TPS22917DBVR load switch for the LNA/Si4732 rail, depending on the shutdown-state test.
- **Backup:** TPS63802DLAR (documented load disconnect per the power track's datasheet read, which LIFE did not re-verify). RT6150BGQW only after its datasheet is read (Iq, load disconnect, pinout unread). TPS62840DLCR and TPS63060DSCR only matter for 3 cells with lithium and are at 0 stock.
- **Lifecycle:** TPS63900DSKR: ti.com 'ACTIVE' + DigiKey 'Active' (https://www.ti.com/product/TPS63900). TPS63802DLAR: ti.com 'ACTIVE' + DigiKey 'Active'. TPS22917DBVR: ti.com 'ACTIVE' + DigiKey 'Active'. RT6150BGQW: DigiKey 'Active' only.
- **Stock / lead time:** TPS63900DSKR 2,769 (26 wk, $2.463 at 10). TPS63802DLAR 12,355 (26 wk). TPS22917DBVR 111,982 (26 wk). TPS62840DLCR 0 (1,917 expected 04-Jan-2027). RT6150BGQW 4,303 (13 wk). Other distributors unread.
- **Confidence:** Medium. Efficiency about 87-94% per the power track's reading of the datasheet figure; the repo's 85% is conservative.
- **Bench test:** Output state with EN low and the load connected. UVLO hiccup on a tired pack at 0 C and -20 C (restart near 1.75 V). Burst-mode ripple and harmonics near 21.5 MHz, 100 MHz and 121.5 MHz. Real efficiency at 30-80 mA.

### Cells and holder

- **Choice:** 2 x AA alkaline with Keystone 2462RB.
- **Backup:** Keystone 2464 (3 x AA) if the LNA is populated or the owner wants margin. Energizer L91 (lithium) only on 2 cells. AAA is not supported: 2xAAA gives 18 h even at zero LNA current (my run and the repo script, normal audio).
- **Lifecycle:** 2462RB DigiKey 'Active' (https://www.digikey.fr/fr/products/result?keywords=2462RB). 2464 DigiKey 'Active' (LIFE). L91 DigiKey 'Active', but the -BP-x pack codes are obsolete.
- **Stock / lead time:** 2462RB 502 in stock (thin for batch plus spares), 14 wk. 2464 14,050 in stock, 11 wk. L91 115,940 in stock; capacity UNREAD.
- **Confidence:** Medium. 2xAA gives about 35-45 h with no LNA and 21-25 h with an SPF5043Z, in the repo model.
- **Bench test:** Full discharge at 25 C and 0 C with the real loads. Measure pack sag at low temperature during audio peaks.

### Audio amp and speaker

- **Choice:** PAM8302AASCR for the amp. Speaker is OPEN: bench-listen CMS-405-158N-67 (IP67) against PUI AS04008PS-4W-WR-R. Default to the IP67 part only if the listen test passes.
- **Backup:** The other speaker. CMS-3060-128SP-67 (30 mm, IP67, 680 Hz-10 kHz). CMS0201KLX is 0 stock (1,000 expected 19-Apr-2027).
- **Lifecycle:** PAM8302AASCR DigiKey 'Active'. CMS-405-158N-67, CMS-3060-128SP-67 and AS04008PS-4W-WR-R DigiKey 'Active' (LIFE). Manufacturer pages unread.
- **Stock / lead time:** PAM8302AASCR 60,182 (28 wk). CMS-405-158N-67 553 (18 wk, $3.452 at 10). CMS-3060 703 (17 wk). AS04008PS 3,432 (28 wk, $5.753 at 10).
- **Confidence:** Low-medium. IP67 speakers respond from 680 Hz (resonance 850 Hz) while the firmware tone and the ELT sweep run 300-2000 Hz. The IP67 part is rated -20 to +60 C, the PUI part's 'Water Resistant' has no IP number. 5 mW and 20 mW SPL estimates at 10 cm are the power track's arithmetic.
- **Bench test:** Listen to a 300-1600 Hz sweep through each speaker in the real cavity at 5-50 mW. Measure spray resistance of the assembled case, not the component.

### Display and connector

- **Choice:** Sharp LS013B7DH03 with Panasonic AYF531035 FPC connector (10 pos, 0.5 mm, the part Sharp's spec recommends per the ui_mech track).
- **Backup:** None equal. LS013B7DH05 is not stocked at DigiKey in small quantities. Kingbright DC10EWA LED bar is a weak fallback.
- **Lifecycle:** LS013B7DH03: DigiKey 'Active' (https://www.digikey.com/en/products/detail/sharp-microelectronics/LS013B7DH03/5300387). AYF531035: DigiKey 'Active' (LIFE). Sharp's own page unread.
- **Stock / lead time:** LS013B7DH03 33,295 in stock, 28 wk, $9.60 at 10 (sole source). AYF531035 14,875, 17 wk.
- **Confidence:** Medium. Display spec LD-26X06A is dated 2014: supply 2.7-3.3 V (3.6 V abs max), VIH = VDD-0.1 V, SCLK 1.1 MHz, -20 to +70 C, no seal or adhesive on the panel. The AYF531035 pad side and tail thickness match was not verified (LIFE).
- **Bench test:** Current at a live-bar update rate (spec only gives 1 Hz). Cold behaviour at -20 C. Sunlight readability. Check the 3.3 V rail stays at or under 3.3 V.

### Controls and sealing

- **Choice:** Channel switch Knitter MTE 106 D (IP67 per DigiKey, M6 panel mount). 3 buttons MEC 3FTH9 (IP67) under a printed boot. BNC Amphenol 112575 panel jack with a gasket. Vent Jacob JDAE12PA/SW. Pomona 3839 as BNC cap candidate (IP not listed).
- **Backup:** Switch: E-Switch 200AWMSP1T1A1M2QE (IP67 on the DigiKey page, PCB mount) or Knitter TST 1 D. Buttons: MEC 5GSH935. BNC: 112424. Dropped: C&K L102011SS03QE and 7101SYCQE (no IP rating, not stocked), Amphenol 112404 (PCB jack), Telegartner 100021254 (marketplace).
- **Lifecycle:** All DigiKey 'Active' (LIFE): MTE 106 D, TST 1 D, 200AWMSP1T1A1M2QE, 3FTH9, 5GSH935, 112575, 112424, JDAE12PA/SW, Pomona 3839. No manufacturer page was read for any of them. Only the -WW variant of the Knitter MTE series is discontinued.
- **Stock / lead time:** MTE 106 D 398 (10 wk, $7.213 at 10), TST 1 D 387, 200A 379 (12 wk, $3.893), 3FTH9 6,371 at DigiKey and 5,338 at TME (20 wk), 5GSH935 6,744, 112575 3,268 (12 wk, $2.344), 112424 463, JDAE12PA/SW 9,879 (12 wk, $2.856), Pomona 3839 246 (2 wk, $6.17).
- **Confidence:** Low on IP claims. IP67 on a switch, speaker or tactile covers the component, not the printed case. No IP-rated BNC was found.
- **Bench test:** Spray and immersion test of the assembled case with the cap on and with the antenna plug mated. Hydrogen vent from the alkaline compartment (no vent part validated).

### Enclosure

- **Choice:** 3D-printed shell with an O-ring door and an NBR or EPDM O-ring (the Sharp spec bans chloroprene and oxime-cure silicone near the polarizer). The O-ring has no MPN.
- **Backup:** Buy 1-2 Hammond 1554MPB1 (88.9 x 88.9 x 61 mm, IP66, $19.487 at 10) for a sealed prototype. 1557BAGY (80 x 80 x 60 mm) is smaller still. Both are too small for the 90 x 90 mm PCB.
- **Lifecycle:** 1554MPB1 and 1557BAGY DigiKey 'Active' (LIFE). No printed-case supplier or price verified.
- **Stock / lead time:** 1554MPB1 70 in stock plus 727 factory, 4 wk. 1557BAGY 10 plus 339 factory, 4 wk.
- **Confidence:** Low. No quote and no IP evidence for the printed route.
- **Bench test:** Measure the inside of a real 1554MPB1 before any PCB order. Print and spray-test a door.

### Clock/TCXO and LO accuracy

- **Choice:** No TCXO. Calibrate the 100 MHz LO offset once per unit and store it in firmware.
- **Backup:** Jauch O 25,0-JT21ETE-A-K-3,3-LF (Active, 1,969, clipped sine, 1.5 mA max) only for a Si5351C design, with a squaring buffer. The Si5351A (10-MSOP) has no CLKIN.
- **Lifecycle:** Jauch part: DigiKey 'Active' (LIFE), manufacturer page unread.
- **Stock / lead time:** 1,969 at DigiKey, 16 wk.
- **Confidence:** Medium. 20 ppm of 100 MHz is 2.0 kHz against a ±6 kHz ELT drift (secondary source) and the 6 kHz Si4732 filter.
- **Bench test:** Temperature sweep of the LO offset. AFC pull-in range.

## Claims the reviewer refuted or downgraded

- **[power]** SPF5043Z draws 46 mA at the 3.3 V rail, so 2xAA gives 18.7 h and 2xAAA is unusable.
  - The 46 mA figure is the datasheet IDQ at VD = 5 V. The receiver track's datasheet read gives 25 mA at VD = 3 V (https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/414/SPF5043Z.pdf, as quoted by that track; I did not re-open it). DigiKey's 'Current - Supply 46mA' row does not state the test voltage. My re-run of tools/power_budget.py gives 24.8 h at LNA 25 mA with LO 3 mA, 23.8 h with LO 5.5 mA, and 21.3 h with LO 12 mA. The conclusion survives: an SPF5043Z cannot meet 24 h with margin on 2xAA. The 18.7 h figure is overstated, and the current at 3.3 V is still unmeasured.
- **[power]** SIT8008BI-73-33E-100.000000 is a LO candidate, and the TPS22917 load switch is needed because the oscillator's disable current is almost its run current.
  - That reasoning applies only to the 'E' (output-enable) variant. DigiKey (via LIFE) lists disable current 4.2 mA max, ±50 ppm (±5 kHz at 100 MHz), 2.0x1.6 mm, and factory-only stock of 15,714 with no warehouse quantity. The 'S' (standby) variant SIT8008BIF11-33S-100.000000 is Active at DigiKey with 2,729 in stock plus 53,744 factory stock (re-read by me), ±20 ppm, 2.5x2.0 mm. The SiT8008 datasheet (https://www.sitime.com/datasheet/SiT8008, pdftotext line 63) gives standby current 2.1 uA typ / 4.3 uA max with ST = GND. The LO therefore does not need a power switch. TPS22917 is still justified for the LNA and the Si4732 if the TPS63900 output state in shutdown proves unknown, but not for the oscillator.
- **[receiver]** R3m runs about 26-31 h on 2xAA.
  - The model value depends on IF-amp current that no part was selected for. My run uses Si5351 at 30 mA (22 core plus 8 drive, with the Si4732 removed), AD8310 8 mA, no LNA, 3.3 V rail, normal audio, and the repo's 85% converter efficiency. It gives 26.5 h at 5 mA IF amp and 22.2 h at 15 mA. Realistic range is 22-27 h, and the IF amp has no named part.
- **[receiver]** TSY-13LNB+ is an acceptable low-current LNA option for 121.5 MHz.
  - The track quotes gain only at 0.5 GHz (14.7 dB) and 7.7 mA at 2.7 V. I could not read the datasheet (minicircuits.com/pdfs returned 403). Whether the part is specified, matched and stable at 121.5 MHz is UNVERIFIED. It also needs a 2.5-2.9 V supply, which means an LDO or dropper that no track named or lifecycle-checked. SPF5043Z is the only LNA with datasheet figures at 100 MHz (22.6 dB gain, 0.6 dB NF at 3 V, per the receiver track). Treat the TSY-13LNB+ as an unverified bench footprint, not a design choice.
- **[receiver]** The LO/mixer budget is about 6 mA (repo) or 8 mA (receiver's estimate), and the power track used 4.5 mA.
  - The tracks disagree: 3 mA (repo), 3.5-3.8 mA (mcu track, 20 MHz datasheet figure), 4.5 mA (power track, DigiKey max), 8 mA (receiver). The SiT8008 datasheet gives Idd 3.8 mA typ / 4.5 mA max at 20 MHz only. Fig. 7 plots Idd against frequency on a 3-6 mA axis up to 110 MHz, and I could not extract the 100 MHz value as text. LIFE reads about 5.5 mA at 100 MHz and 3.3 V from that plot, which I did not independently confirm. Driving +3 dBm into the ADE-1L+ from a 3.3 V CMOS output through a resistive pad adds roughly 7 mA (my arithmetic: series R of about 185 ohm for 0.9 Vpp at the fundamental; UNVERIFIED). Use 8-12 mA as the planning figure for LO plus drive until measured.
- **[mcu_digital]** STM32U073KCU6 has an identical pinout to the U083KCU6 on all 72 rows, so it is a drop-in.
  - Not independently confirmed. LIFE marked the U073 'confirmed: false' (ST status page unreadable, pin compatibility not checked). I could not reach ST either (st.com timed out). DigiKey status was re-read by me: Active, 5,956 in stock, 52 weeks, $3.117 at 10. The track's pin-table comparison is plausible but a single reader's result. Verify against DS14548 and DS14463 pin tables before the PCB is released.
- **[ui_mech]** Telegartner 100021254 BNC cap is a candidate (status and stock NOT verified in the track).
  - LIFE found it is a DigiKey Marketplace listing (100 pcs held by Telegartner Inc, purchase limit once per 30 days). digikey.fr says 'no longer available at DigiKey', and Telegartner's own site returned 403. TME has 28 in bags of 5. That breaks the owner's rule against single-source marketplace parts. Drop it. Pomona 3839 is Active at DigiKey with 246 in stock and a 2-week lead time, not marketplace, but its IP rating is not listed.
- **[ui_mech]** Jacob JDAE12PA/SW is IP66/IP68/IP69 with a PES membrane.
  - LIFE read DigiKey as IP66/IP68 only. The IP69 and PES claims come from the Jacob datasheet that ui_mech read (https://www.jacob-gmbh.de/fileadmin/import/documents/english/JDAExxPAzzzz.pdf) but LIFE could not reproduce them (Jacob site 404). Use IP66/IP68 until the datasheet is re-read.
- **[ui_mech]** Prices in EUR (BNC 112575 EUR 2.154, Hammond 1554MPB1 EUR 17.907, 1557BAGY EUR 12.205, Knitter MTE 106 D EUR 6.628, E-Switch 200A EUR 3.577).
  - LIFE read USD on DigiKey US: 112575 $2.344, 1554MPB1 $19.487, 1557BAGY $13.28, MTE 106 D $7.213, 200AWMSP1T1A1M2QE $3.893. The EUR figures came from digikey.fr, and LIFE could not reproduce them. Not a lifecycle problem, but the BOM must state the currency and the date.
- **[docs]** R2 mixer SN74CB3Q3253 should stay 'open/provisional' (the audit never proved it at 121 MHz).
  - The receiver track's datasheet evidence settles it: S-to-A propagation delay 1.5-6.7 ns against a 4.1 ns half-period at 121 MHz, and control-input dynamic current of 0.23 mA/MHz (about 28 mA at 121.5 MHz by my arithmetic: 0.23 x 121.5 = 27.9). With the Si5351 LO only 10 kHz from the beacon channel in low-IF, R2 is dropped, not kept provisional.
- **[power]** 2 x 470 kOhm battery divider with a 100 nF capacitor is acceptable, TPS3839 can be dropped.
  - The mcu track keeps 2 x 47 kOhm because the ADC maximum source impedance is 50 kOhm at the slowest sample time. Both are inferences. 470 kOhm plus 100 nF reservoir is plausible, but ADC input leakage across 470 kOhm (for example 50 nA x 470 kOhm = 23 mV, about 2% of a 1.2 V node) is not budgeted. The 47 kOhm option is datasheet-safe but draws 19-57 uA, which does matter after months in a drawer. Keep 470 kOhm provisional pending a bench accuracy check, with 47 kOhm as the fallback.

## Decisions that are the owner's

1. Cell count, chemistry and the 3-cell door. Recommendation: stay on 2 x AA alkaline with no LNA. My repo-model run gives 35-45 h (LO 3-12 mA), 21-25 h with an SPF5043Z, and 3xAA about 30-37 h with it. The LNA decides the cell count, so measure first. Do not support 2 x AAA: 18 h even at zero LNA current. Lithium is not needed for the baseline. L91 capacity is unread, and 3 x lithium sits at 5.37-5.49 V against the TPS63900 5.5 V recommended maximum.
2. Is 24 h a requirement? It is a proposal in research/04 3.3, not an owner requirement. The reference VK3YNG unit documents 3+ h (S3) or 8+ h (S2) on alkaline (research/01). Confirm the target and the temperature it applies to.
3. Minimum operating temperature. Display, IP67 speaker and the D60-sheet Si4732 are all rated to -20 C only, and alkaline capacity falls in the cold. If SATER winter use goes below -20 C, parts must change.
4. Case: does '100 x 100 mm' mean external? How thick can it be (the repo assumed about 34-35 mm)? Is a printed case acceptable, or must it be a catalogue IP66 case? The Hammond 1554MPB1 (88.9 x 88.9 mm) forces a PCB of about 75 mm. The IP67 speaker saves roughly 6 mm of stack height.
5. IP target: IPX4 splash, or IP67 immersion? No IP-rated BNC or sealed case is verified, and the battery compartment needs a hydrogen vent.
6. Approve a single large purchase (52-week lead times on all ST parts, 28 weeks on the Sharp display, 18 weeks on the ADE-1L+). Buy about 30 MCUs, 25 Si4732, 25+ ADE-1L+, 20+ displays and the spares in one order. Accept DigiKey shipping and VAT, and decide whether JLCPCB/LCSC assembly is wanted (LCSC stock for the MCU, TPS63900 and converter parts was not readable).
7. MCU choice: STM32U073KCU6 (256 KB / 40 KB) or STM32U031K8U6 (64 KB / 12 KB, available at two distributors). Needs a firmware size estimate. The core is float-based on a Cortex-M0+ with no FPU.
8. Speaker: low-frequency response (300 Hz sweep floor) versus waterproofing. Decide after a bench listen test of CMS-405-158N-67 and AS04008PS-4W-WR-R.
9. Bearing accuracy pass criterion and protocol (docs/bench-plan.md D versus research/04 section 5 differ). 'To be agreed with SATER users' is not recorded anywhere.
10. Programming, debugging and calibration path for the batch without USB-C (SWD pads, pogo jig, bootloader button), and how power is switched.
11. Accept R3m as a paper fallback only, or fund an early breadboard of it? Choose whether prototype 1 goes ahead with R1 only.
12. Whether to build with an LNA footprint at all (SPF5043Z verified at 100 MHz, TSY-13LNB+ unverified at 121 MHz and needs an LDO).
13. Clean-room wording in README (the project name contains 'Sniffer' and antenna dimensions come from the MK4 manual), and regulatory handling (RED/CE) for units given to volunteers.

## Not verified

- Whether the Si4732-A10 AM current is about 15.4 mA at 3.3 V (all figures are from the Si4730/31/34/35-D60 datasheet; the Si4732-A10 has only a 2021 data short). Also its AM RSSI accuracy, its supply range, and whether its -20 C minimum applies.
- ST's own lifecycle status for STM32U073KCU6 and STM32U031K8U6 (ST page timed out; only DigiKey 'Active'). Pin parity of the U073 with the U083 (track claim only). U031 flash and SRAM adequacy. U073 availability at Mouser, Farnell and LCSC.
- Manufacturer lifecycle pages for ADE-1L+ (403), AD8310, AD8307, AD607 (ADI timeouts), Si5351 (Skyworks 404), SiT8008 (SiTime 404), PE4140B-Z datasheet (404) and every Hammond, Same Sky, MEC, Knitter, E-Switch, Panasonic, Jacob and Amphenol part. All of these rest on DigiKey status alone.
- The ADE-1L+ datasheet numbers (Level 3, 5.2 dB conversion loss, IP3 +16 dBm) were not independently read by me (403). The spur suppression of its 2x2 / 3x3 products at 100 MHz LO is not in the datasheet according to the receiver track. My ILS-localizer spur claim (110.75 MHz carrying an ILS channel) rests on the 108-112 MHz band from Wikipedia and on my memory of channel spacing, so check an official ILS channel table.
- The LO current at 100 MHz (SiT8008 Fig. 7 plot not extracted as text; LIFE reads about 5.5 mA) and the 50-ohm drive cost (about 7 mA, my arithmetic). The +3 dBm drive from a 3.3 V CMOS output through a pad. The Si5351 output current at 143 MHz.
- The TSY-13LNB+ performance at 121 MHz (datasheet gain quoted at 0.5 GHz only) and the supply part for its 2.5-2.9 V range (no LDO named). The TPS22917 enable polarity (the TI page also lists a -L variant).
- Whether TPS63900 disconnects its output when EN is low (no load-disconnect statement found). The TPS63802 load-disconnect and the 11 uA Iq were not re-read by LIFE.
- Mixer-conversion claims of the 21.5 MHz IF being in the 13 m broadcast band (repo claim, no source). The 24 h target for cold and the 0.7 cold-capacity factor (power track's own sensitivity). Energizer L91 capacity and voltage curve.
- IP ratings of the assembled case, BNC, speaker mounting, buttons and switch mounting. IP rating of the PUI AS04008PS-4W-WR-R ('Water Resistant', no IP number). IP69 of the Jacob vent.
- The panel pad side of the Sharp tail versus the Panasonic AYF531035, and the switch lever length for gloves (Knitter MTE 106 D).
- The IF-amplifier chain for R3m (no part selected), adjacent-channel rejection of the 15 kHz crystal filter (18 dB at ±25 kHz per its datasheet), and the 1.5 kohm termination matching to the ADE-1L+ and AD8310.
- Whether a TEF6686 or any other AM tuner reaches 21.5 MHz (not verified).
- All battery-life hours in this report are model outputs from tools/power_budget.py with the repo's assumed 85% efficiency, 85% derate and 1.25 V cell average, not measurements.

## Lifecycle of the newly proposed parts
All 42 were read as Active at DigiKey (second-hand where the manufacturer page could not be read). Full rows with URLs, stock and lead times are in `parts-lifecycle.md`.
