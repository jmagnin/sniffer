# YotasaweSniffer architecture v1 (after the lifecycle audit and reassessment)

Status: **proposal, nothing bench-tested**. This version replaces v0 after the parts audit (`parts-lifecycle.md`) and the full reassessment (`reassessment.md`, the authoritative detail).
Inputs: `research/01..04`, `block-schematic.svg`, `pcb-sketch.svg`, `power-budget.md`, `three-cell-evaluation.md`, `collaborator-superhet-evaluation.md`, `bench-plan.md`.
Facts that come only from secondary sources or from the project owner are marked **[U]** (unverified). Statuses, stock and prices are DigiKey (some TME) snapshots of 2026-12-13, many second-hand because manufacturer pages could not be read.

## Requirements (from the owner)
- Two AM channels: 121.500 MHz (real ELT) and 121.375 MHz (exercise beacons, said by the owner to carry the same signal as real ELTs **[U]**, no published source). 406 and 243 MHz are out.
- Receive only. Minimalist, intuitive, glove-friendly UX. **Runtime: 4-5 h of consecutive sniffing** (owner, 2026-12-27: power consumption is no longer a big deal; this replaces the earlier battery-first priority and the 24 h proposal). Bearing accuracy, robustness and availability now drive choices.
- Device at most 100 x 100 mm, solid, ideally waterproof. Batch of 10-15 units, reasonable budget. Parts may come from China.
- Independent implementation: the VK3YNG unit is closed and unlicensed. We use the public concept (auto-ranging RSSI, range indication, pitch tone) and starting antenna dimensions from its public manual (cited); no firmware, PCB, text or name is copied.

## What changed in v1
- **R2 (the SN74CB3Q3253 low-IF chain) is dropped.** The CB3Q3253 has a 1.5-6.7 ns select-to-output delay against a 4.1 ns half-period at 121 MHz and about 28 mA of control current by extrapolation (track's arithmetic), and its LO would sit 10 kHz from the beacon channel.
- **R1 keeps the Si4732 behind a real mixer chain:** Mini-Circuits ADE-1L+ and a fixed 100 MHz SiTime oscillator. Both are the reviewer's picks, with statuses read at DigiKey.
- **The LNA is unpopulated by default.** SPF5043Z draws 25 mA at 3 V (46 mA at 5 V, datasheet read by the receiver track), which alone puts 2 x AA at about 21-25 h in the model.
- **MCU: STM32U083KCU6 is not buyable** (superseded again on 2026-12-27: the owner chose the ESP32-C6, see decision 11) (stock 0, 52 weeks). Primary is now the STM32U073KCU6, backup the STM32U031K8U6. ST's own lifecycle page was unreadable, and pin parity is unconfirmed.
- **New finding:** the R1 2 x 2 mixer spur falls inside the 108-112 MHz ILS localizer band for both channels (see risks).

## Decisions
| # | Decision | Why | Confidence |
|---|---|---|---|
| 1 | **DF method: single-antenna RSSI** with a directional antenna | Cheapest and lowest-power. Doppler and interferometer need arrays and more current. | High on method. Bearing accuracy is **[U]**: +-10-20 deg is our estimate; 2-10 deg rms is a Wikipedia figure for professional systems. Measure it in the field. |
| 2 | **Receiver R1 (primary): bandpass filter, optional bypassable LNA (default unpopulated), ADE-1L+ mixer, fixed 100 MHz LO, wideband 21.5 MHz LC filter, Si4732-A10-GS as a tunable AM receiver** (IF 21.500 / 21.375 MHz, below the AN332 ceiling of 23 MHz) | One fixed oscillator, no synthesiser. A 125 kHz retune of the Si4732 changes channel. AM audio is built in, so the sweep can be heard. The Si4732 AFC properties (AN332) are the mitigation for LO error plus ELT drift. Si4732: DigiKey Active, 522 in stock, 8 weeks, $4.47 @1 (single source, buy about 25 for the batch). | **Low-medium** until bench A1-A5 pass. Every Si4732 AM number is from the Si4730/31/34/35-D60 datasheet, and its own sheet is a 2021 data short. |
| 3 | **Fallback R3m (paper design only): ADE-1L+, Si5351 LO (supradyne, 142.9 MHz for a 21.4 MHz IF), ECS-96SMF21A15 crystal filter (15 kHz), IF amplifier (no part selected), AD8310 or AD8307** | Fixed crystal filter and log detector (about 90-95 dB) avoid R1's AGC and 6 kHz filter unknowns. | **Low.** No IF amplifier part, Si5351A-B-GTR and AD8310 show 0 stock at DigiKey (expected 22-Dec-2026 and 21-Jan-2027), Si5351 current at 143 MHz is unspecified. Not for the batch board. |
| 4 | **Channel control: 2-position detented SPDT switch** (Knitter MTE 106 D; the IP67 rating and the contact form are the proposal's claims, **not verified**; the one DigiKey page that shows IP67 and SPDT is the E-Switch 200AWMSP1T1A1M2QE, the backup), both throws on separate MCU inputs; banner always visible, different sounds | Switch position is the state. Open wire reads Unknown. Never rely on colour alone. | High on UX. IP rating is the component's, not the assembled case's. |
| 5 | **Display: Sharp LS013B7DH03 memory LCD** (DigiKey Active, 33,295 in stock, 28 weeks, $9.60 @10, sole source) with Panasonic AYF531035 FPC connector | Only candidate that shows the hatched banner and live bar, sunlight-readable. | Medium. Spec dated 2014, supply 2.7-3.3 V, cold limit -20 C, current at a live update rate **[U]**. |
| 6 | **UX: 3 buttons (POWER, AUDIO, MARK), no menus**, auto-ranging, pitch tone. Buttons: MEC 3FTH9 (IP67 claimed, unverified) under a printed boot | Gloves, rain, stress. See `research/04-firmware-ux.md` (partly superseded). | High on UX, low on IP claims. |
| 7 | **Firmware: ESP-IDF (owner choice, 2026-12-27; replaces PlatformIO), portable C++17 `core/` library tested on the host with `make -C firmware test`** | Volunteer-maintainable. Detector only labels (ELT/EXO vs CARRIER), never mutes a carrier. The core uses float and `std::exp` on a Cortex-M0+ without an FPU, run time unchecked. | Medium (judgment call). |
| 8 | **Antenna: external 3-element Yagi on BNC** (coax, BNC plug and balun are **not specified**; the MK4 manual design uses RG174, 815 mm) | Lambda/2 is 1.23 m. Starting dimensions from the VK3YNG manual (p.17, 10 mm tube): elements 1237 / 1178 / 1118 mm, spacing 373 mm, boom about 0.75 m. A tape-measure version must be re-tuned. | Medium. Build, measure SWR, tune. |
| 9 | **Form factor: 90 x 90 mm PCB in a 100 x 100 mm sealed case**, RF in a shield can near the BNC, 2 x AA on the back | See `pcb-sketch.svg`. The Hammond 1554MPB1 (88.9 mm) and 1557BAGY (80 mm) do not fit this PCB. | Concept only. Depth stack unchecked. |
| 10 | **Enclosure: 3D-printed shell with an O-ring door** (NBR or EPDM, no chloroprene or oxime-cure silicone near the LCD polarizer). Buy a Hammond 1554MPB1 only as a sealed prototype reference. | No verified catalogue case fits. | Low. No printed-case supplier, price or IP evidence. |
| 11 | **MCU: ESP32-C6 (owner decision, 2026-12-27).** Module and board not yet chosen; the owner already has one ESP32-C6 board (model and chip revision to be confirmed). Lifecycle, stock, lead time and chip revision of the candidate modules are **being checked** (the earlier STM32U073 / STM32U031 / R7FA2L1 choices are superseded and kept only in `reassessment.md`). | The 4-5 h requirement removes the power objection (14-19 mA at 80 MHz, radio off, datasheet figure from the earlier review). Open concerns: the 2.4 GHz radio next to a 121.5 MHz receiver (keep it off, shield, place away from the RF can), ADC accuracy for the log-detector RSSI (INL +-10 LSB, and revisions v0.0/v0.1 lose 4 bits, errata ADC-1477), and the radio-off compliance wording. The ayumu-bekki 144 MHz ARDF design is a precedent for ESP32-C6 + Si5351. | Medium until the module check, the chip-revision check and a bench ADC test pass. |
| 12 | **Power: 2 x AA alkaline** in a Keystone 2462RB (DigiKey 502 in stock, thin for batch plus spares), **TPS63900DSKR buck-boost** to 3.3 V (DigiKey 2,769 in stock, $2.46 @10), input current limit unlimited; backup TPS63802DLAR (12,355 in stock). No charger, no USB-C. | Cells swappable in the field. 3 x AA (Keystone 2464) only if an LNA is populated or the owner wants margin. **2 x AAA is unsupported:** 18 h even at zero LNA. | Medium. Output state with EN low and UVLO hiccup on a tired pack are unmeasured. |
| 13 | **Audio: PAM8302AASCR** (60,182 in stock). **Speaker is open:** bench-listen CMS-405-158N-67 (IP67) against PUI AS04008PS-4W-WR-R. | IP67 speakers respond from about 680 Hz, while the ELT sweep goes down to 300 Hz. CMS0201KLX has 0 stock. | Low-medium. |
| 14 | **LO accuracy: no TCXO; calibrate the 100 MHz LO offset once per unit**, SiT8008BIF11-33S-100.000000 (+-20 ppm, standby variant) | +-20 ppm of 100 MHz is 2 kHz, against +-6 kHz ELT drift **[U]** and the Si4732 AFC pull-in of about 2.5 kHz. | Medium. Needs a temperature sweep. |
| 15 | **Sourcing: DigiKey/TME for the parts above; LCSC/JLCPCB where stock and lifecycle are verified.** Every part listed gets a lifecycle status and stock next to it (`parts-lifecycle.md`). | RF chips from marketplaces are a counterfeit risk. Single-source parts (ADE-1L+, Si4732, LS013B7DH03) need one lifetime buy. | High on the rule. |

## Budget
The per-unit estimates in `research/03-components-bom.md` section 7 are older EUR figures that the audit could not reproduce. The reassessment's DigiKey USD snapshots (ADE-1L+ $9.27, SiT8008 $2.21 @10, Si4732 $4.47, display $9.60 @10, STM32U073 $3.12 @10, TPS63900 $2.46 @10) are not yet rolled up. Customs and VAT on China orders are unresolved (budget about +30% on goods value). `research/03` section 7.1 gives a priced-row sum of about USD 47-49 per unit, which is arithmetic and **incomplete** (it excludes the holder, O-ring, passives, PCB, case, antenna and cells). Treat any total as **[U]** until the BOM is rebuilt from the current parts.

## Battery estimate (updated 2026-12-27: requirement is 4-5 h)
See the 4-5 h check at the end of `power-budget.md`. In the model a 2 x AA pack allows a rail of about 270 mA at room temperature and normal audio, and about 190 mA at 0 C and loud audio (capacity factor 0.7, unverified), so **power no longer constrains the receiver, LNA or MCU choice**. 2 x AAA allows about 109 mA / 76 mA: R1 with an LNA fits (about 37 mA beyond the Si4732 against 44 mA allowed), and R3m's whole rail of about 60-70 mA at loud audio is not ruled out either, but the margin is thin and rate-dependent capacity loss at those currents is not modelled. The text below is the earlier 24 h analysis, kept for the record.

See `power-budget.md` and `tools/power_budget.py`. It is a model, not a measurement. The model gives **2 x AA about 38-50 h with no LNA** (LO 3-12 mA) and **about 22-26 h with an SPF5043Z at 3 V** (the reviewer's own run gave 35-39 h and 21-25 h with slightly different loads). The LO current is the weakest input (tracks used 3, 4.5, 5.5 and 8 mA; planning figure 8-12 mA total).
**24 h is a proposal in `research/04`, not an owner requirement**, and the reference VK3YNG documents only 3+ to 8+ h on alkaline. The owner must confirm the target and the temperature it applies to. Display, IP67 speaker and the Si4732 D60 sheet are rated to -20 C only, and alkaline capacity falls in the cold.

## Top risks, in order
1. **R1 is untested.** RSSI window under the Si4732 AGC, mixer spurs, image rejection (78.5 / 78.625 MHz), and overload from airband traffic mixing into the 2.3-23 MHz input. R1 has only a wideband LC filter at 21.5 MHz, because two channels 125 kHz apart cannot share a fixed 7.5-15 kHz crystal filter. Mitigations to test: read the AGC index with a blocker present (bench A7); AN332 also lists AGC override and AFC properties (named by the receiver track, names not re-verified here). Bench A1-A5.
2. **A mixer spur inside the ILS band.** The 2 x 2 product (2RF - 2LO = IF) falls at RF = 110.75 MHz (channel 121.500) and 110.6875 MHz (121.375), inside the 108-112 MHz ILS localizer band. The 3 x 3 spur is at 107.17 MHz and the 4 x 4 at 105.4 MHz, near the FM broadcast edge. This is arithmetic, not measured. The preselector needs at least three poles and an ILS-frequency generator test.
3. **Channel filter versus ELT drift.** The Si4732's widest AM filter is 6 kHz (AN332 lists 6/4/3/2/2.5/1.8/1 kHz) while ELT drift is about +-6 kHz **[U]**. Mitigation: Si4732 AFC (pull-in 115 ppm, about 2.5 kHz at 21.5 MHz), plus a per-unit LO calibration. No firmware channel search (it is forbidden by `research/04`).
4. **Waterproofing is unproven.** IP67 on a switch, speaker or button covers the component, not the printed case. No IP-rated BNC is verified (the Telegartner cap is a DigiKey marketplace listing). The alkaline compartment needs a hydrogen vent.
5. **Supply and lifecycle.** STM32U083 0 stock; CMS0201KLX 0 stock; Si5351A-B-GTR and AD8310ARMZ-REEL7 0 stock; ADE-1L+ 18-week and ST parts 52-week lead times; Sharp display 28 weeks; NXP SA615/SA605/SA612, SN74CBT3253PWR, NKK M2012SS1W01 and BAP64 are obsolete. Mini-Circuits, ST, SiTime, Skyworks and ADI lifecycle pages were not readable, so statuses are DigiKey's.
6. **ELT waveform and bearing accuracy are unverified.** The detector only labels, never gates. Measure accuracy in the field.

## Open owner decisions (this is a summary; the full list of 13 is in `reassessment.md`, including the project name and the clean-room wording)
1. Cell count and chemistry: stay on 2 x AA alkaline, no LNA, until the LNA question is measured. 3 x AA, lithium, and the 3-cell door are in `three-cell-evaluation.md`.
2. ~~Is 24 h a requirement?~~ Resolved 2026-12-27: 4-5 h consecutive sniffing. Still open: the temperature it applies to and the minimum operating temperature (-20 C parts).
3. Does "100 x 100 mm" mean external? How thick? Is a printed case acceptable? IP target: IPX4 splash or IP67 immersion?
4. Approve one large purchase (about 30 MCUs, 25 Si4732, 25+ ADE-1L+, 20+ displays and spares) given the lead times.
5. ~~MCU: STM32U073 or STM32U031~~ Resolved 2026-12-27: ESP32-C6, built with ESP-IDF. Still open: which module or board, and the chip revision.
6. Speaker: low-frequency response versus waterproofing, after a bench listen test.
7. Bearing-accuracy pass criterion and protocol (to agree with SATER users).
8. Programming and calibration path without USB-C (SWD pads, pogo jig, bootloader button) and how power is switched.
9. Accept R3m as a paper fallback only, or fund an early breadboard.
10. Whether to include an LNA footprint at all; regulatory handling (RED/CE) for units given to volunteers.

## Next steps
1. Bench-prototype R1 on a breadboard or dev boards (ADE-1L+, 100 MHz oscillator through a pad, Si4732 board, wideband LC filter) and run `bench-plan.md` A and B: RSSI window, AGC behaviour, retune and settle time, image and spur response (including the ILS band), LO current, rail current.
2. Measure the benefit of an LNA (SPF5043Z, which has datasheet figures at 100 MHz; the TSY-13LNB+ only if its 121 MHz data is confirmed) with and without it on a Yagi at a rural site, to decide whether an LNA is needed at all.
3. Ask the departmental ADRASEC what direction-finding kit they use and record a 121.375 MHz exercise beacon.
4. Simulate, build and tune the Yagi, and measure SWR.
5. Order MCU, Si4732, ADE-1L+, display and cells for the whole batch in one go once the owner approves, then draw the schematic and layout in KiCad.
6. Wire the `core/` library to hardware drivers (core logic and host tests exist).
7. Build 2-3 prototypes, field-test bearing accuracy, then order the batch of 10-15.

## Owner decisions already made (2026-12-13)
- **Name:** YotasaweSniffer (chosen by the owner; whether "Sniffer" is too close to the VK3YNG product name is an **open question**, reassessment owner decision 13). **Licence:** MIT for firmware and hardware files (see `../LICENSE`); the open ARDF design we studied uses CERN-OHL-P-2.0 and is only a reference.
- **Battery:** AA or AAA cells. v1 recommends 2 x AA alkaline; AAA is unsupported. No charger or USB-C.
