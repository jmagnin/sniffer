# YotasaweSniffer architecture decision v0: SATER 121.5 / 121.375 MHz sniffer

Status: **proposal, nothing bench-tested**. Inputs: `research/01..04`, `block-schematic.svg`, `pcb-sketch.svg`, `power-budget.md`.
Facts that come only from secondary sources or from the project owner are marked **[U]** (unverified).

## Requirements (from the owner)
- Two AM channels: 121.500 MHz (real ELT) and 121.375 MHz (exercise beacons, same signal as real ELTs **[U]**). 406 and 243 MHz are out.
- Receive only. Minimalist, intuitive, glove-friendly UX. Battery life and bearing accuracy first.
- Device at most 10 x 10 cm, solid, ideally waterproof. Batch of 10-15 units, reasonable budget. Parts may come from China.
- Clean-room design: the VK3YNG unit is closed and unlicensed, so we copy the concept only (auto-ranging RSSI, range digit, pitch tone), not its firmware, PCB, text or name.

## Decisions

| # | Decision | Why | Confidence |
|---|---|---|---|
| 1 | **DF method: single-antenna RSSI** with a directional antenna and an auto-ranging attenuator | Cheapest and lowest-power. Doppler and interferometer need arrays and more current. | High on method. Bearing accuracy is **[U]**: +-10-20 deg is our estimate, 2-10 deg rms is a Wikipedia figure for professional systems. Measure it in the field. |
| 2 | **Receiver R1: down-converter (fixed LO) + Si4732 as a tunable AM receiver** | One fixed oscillator, no synthesiser. Channel change is a 125 kHz retune of the Si4732. AM audio is built in, so the sweep can be heard. About 15 mA for the AM tuner (datasheet of sibling parts). Key parts in LCSC stock (Si4732-A10-GSR, 123 pcs). | Medium. Not bench-tested. |
| 3 | **Fallback R2: discrete low-IF chain (G1)**: LNA (SPF5043Z), passive-switch mixer (**SN74CB3Q3253**; the SN74CBT3253 is obsolete, see `parts-lifecycle.md`), Si5351 LO, op-amp filter (TLV9062), AD8310 log detector | All of these are in LCSC stock. The SA615/AK2365A superhet (the reference topology) has zero LCSC stock, so it is kept only as a reference. Current is about 35-45 mA (our estimate). Risks: LO leakage near the channel, noise, counterfeit AD8310/Si5351. | Use only if R1 fails the bench test. |
| 3b | **Collaborator's superhet (R3) is not adopted as written** (see `collaborator-superhet-evaluation.md`) | The PGA103 (1.5 MHz bandwidth, +/-4.5 V or more), LM386 (4 V or more) and ESP32-C6 (14-19 mA) fail on datasheet facts, and the model gives about 15 h on 2 x AA. A modified R3 (low-current LNA, PAM8302A, STM32, AD8310, ADE-1L+, 12-16 kHz crystal filter) is a bench alternative to R2. **Correction:** the SN74CBT3253 mixer listed for R2 is specified for 4-5.5 V, not 3.3 V. | High on the part findings, low on any bearing-accuracy ranking. |
| 4 | **Channel control: 2-position detented slide switch**, banner always visible (hatched for exercise), different sounds | Switch position is the state, so nothing to store or forget. Never rely on colour alone. | High on UX. Sealed switch part not found (see risks). |
| 5 | **Display: Sharp LS013B7DH03 memory LCD** (about 8.90 EUR) | Only candidate that shows the hatched banner and live bar, sunlight-readable. Fallback: bi-colour LED plus 7-segment (cheaper, no banner). | Medium. Power at real refresh rate **[U]**. |
| 6 | **UX: 3 buttons (POWER, AUDIO, MARK), no menus**, auto-ranging, pitch tone | Gloves, rain, stress. See `research/04-firmware-ux.md`. | High |
| 7 | **Firmware: PlatformIO, portable C++17 `core/` library tested on the host** | Volunteer-maintainable. Detector only labels (ELT/EXO vs CARRIER), never mutes a carrier. | Medium (judgment call) |
| 8 | **Antenna: external 3-element Yagi on BNC** | Lambda/2 is 1.23 m, so the antenna cannot live inside a 10 cm box. Starting dimensions come from the VK3YNG manual (p.17, VK3VT-based, 10 mm aluminium tube): elements 1237 / 1178 / 1118 mm, spacing 373 mm, boom about 0.75 m. A tape-measure version must be re-tuned, because those dimensions are for tube. | Medium. Build, measure SWR, tune. |
| 9 | **Form factor: 90 x 90 mm PCB in a 100 x 100 mm sealed case**, RF in a shield can near the BNC, 2 x AA on the back | See `pcb-sketch.svg`. Keeps switching noise away from the RF. | Concept only. Depth stack unchecked. |
| 10 | **Sourcing: JLCPCB Economic assembly + LCSC for RF ICs and MCU, EU for cells and switches** | RF chips from marketplaces are a counterfeit risk. Keep 25-30% spares and receive-test each lot. | High |
| 12 | **Power: 2 x AA baseline (AAA allowed but about 2.5x shorter life)** (owner allows AA or AAA), with a boost converter to a regulated 3.3 V rail, no charger, no charge port | Cells are swappable in the field. No USB-C removes the weakest waterproofing point and frees the back of the board. A sealed battery door with an O-ring replaces the connector. Boost part not chosen yet. AAA gives less capacity than AA (typical alkaline ratio is our assumption **[U]**), so expect much shorter life on AAA. | Medium. Recompute life with the real boost efficiency. |
| 11 | **MCU: low-power STM32 (STM32U083 was the BOM pick, no LCSC code found)** | Datasheet Stop 2 825 nA. ESP32 rejected: 2.4 GHz radio next to the receiver. Final pick depends on JLCPCB stock. | Open |

## Budget (excluding the RF front end beyond Si4732)
- Electronics: about 36-43 EUR per unit (minimal), 56-68 EUR (mid), from Octopart/LCSC listings. Re-check before ordering.
- JLCPCB fees: about 50 USD for 15 boards. Each extended part adds 3.07 USD.
- DIY antenna: 15-35 EUR. Total about 50-100 EUR per unit, 750-1,500 EUR for 15 units.
- Customs and VAT on China orders are unresolved. Budget +30% on goods value.

## Battery estimate
See `power-budget.md` (reproducible with `tools/power_budget.py`). It is a model, not a measurement. With datasheet-backed and assumed loads,
**2 x AA gives about 45 h at normal audio with a zero-current LNA, and about 23 h with a 30 mA LNA. 2 x AAA gives about 18 h and 9 h.**
So **AA is the baseline** and AAA is not recommended. The LNA bias current is unknown and decides whether a 24 h target is met.
The earlier 54-90 h figure in `research/04-firmware-ux.md` is superseded.
**3 x AA** would give about 68 h / 34 h (zero / 30 mA LNA) and fits mechanically, but needs owner decisions on lithium cells, case thickness and a 3-cell door. See `three-cell-evaluation.md`.

## Top risks, in order
1. **R1 is untested.** Usable RSSI window under the Si4732 AGC, converter image rejection and phase noise, and IF feedthrough: an IF near 21.5 MHz sits in an HF broadcast band (flagged in `research/02`). Mitigation: bench prototype with a signal generator before any PCB order.
2. **Channel filter versus ELT drift.** The Si4732's widest AM channel filter is 6 kHz while the ELT carrier tolerance is +-6 kHz (the tolerance is from Wikipedia **[U]**). An off-frequency ELT may be attenuated. Mitigation: firmware fine-tune or search around each channel, to be tested.
3. **Waterproofing is unproven.** No switch or connector has a verified IP rating. Needs a gasket design and a tested sealed switch and BNC, and a decision on USB-C versus no port.
4. **ELT waveform details are unverified** (sweep range and rate, modulation depth, duty cycle). The primary texts are paywalled. The detector must only label, never gate.
5. **Bearing accuracy has no verified figure.** Measure in the field.
6. **Supply and customs.** FS8205 had zero stock, SA615 and AK2365A have zero LCSC stock; the **NXP SA615/SA605/SA612 are discontinued** (see `parts-lifecycle.md`).

## Next steps
1. Bench prototype of R1 (LNA/BPF, mixer, fixed 100 MHz oscillator, Si4732 dev board). Measure RSSI versus level, AGC behaviour, retune time, image rejection.
2. Measure the LNA bias current and the real draw of the receiver chain on a current meter (it decides battery life, see `power-budget.md`).
3. Ask the departmental ADRASEC what direction-finding kit they use and get a recording of a 121.375 MHz exercise beacon.
4. Simulate and tune the Yagi. Build one and measure SWR.
5. Pick the MCU from JLCPCB stock, then draw the schematic and layout in KiCad.
6. Wire the `core/` library to hardware drivers (done: the core logic and host tests).
7. Build 2-3 prototypes, field-test bearing accuracy, then order the batch of 10-15.

## Owner decisions (2026-12-13)
- **Battery:** 2 x AA or AAA cells. Consequences: boost converter to 3.3 V, no charger or USB-C, 18650 holder and its protection parts are dropped from the BOM, and `pcb-sketch.svg` was redrawn for 2 x AA with no USB-C.
- **Name:** YotasaweSniffer.
- **Licence:** MIT for firmware and hardware files (see `../LICENSE`). Note: the open ARDF design we studied uses CERN-OHL-P-2.0, which is separate and only a reference.
