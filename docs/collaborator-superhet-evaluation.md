# Collaborator proposal ("R3"): evaluation

Proposal (French, from a collaborator of the owner): input stage with two coupled tuned circuits and a "PGA103" amplifier, ADE-1 mixer, 3-crystal IF
filter at 18 or 30 MHz, AD8307 detector, buffer and LM386 audio amplifier, Si5351 local oscillator driven by an ESP32-C6 that also reads the RSSI.
A follow-up remark: a supradyne mix would give better image rejection (supradyne taken as LO above the signal, LO = RF + IF; see the corrected section below).

Method: parts checked against datasheets by separate analysts, RF-architecture and power analyses, then an adversarial re-check of every claim.
Energy figures are model outputs (`python3 -I tools/power_budget.py`), **not measurements**. Prices and stock are DigiKey snapshots (2026-12-13) and are unverified beyond that date.
This document was updated after the design reassessment (`reassessment.md`, snapshot 2026-12-13): where the two disagree, `reassessment.md` wins.

## Verdict
**R3 as written should not be built, and it should not replace R1.** Its topology (single conversion, crystal IF filter, log detector) is conventional and sound in principle, but three parts fail on datasheet facts.
It is not the same topology as the VK3YNG MK4: per the verifier's fix list the MK4 is dual conversion at 45.1 MHz (from the MK4 manual, not re-read for this update).

**Reassessment update (2026-12-13):** the modified R3 ("R3m", below) is kept as a **paper fallback only**, not for the batch board. It is only worth building if R1 fails the bench tests (A-series in `bench-plan.md`).
Reasons: no IF-amplifier part has been selected; Si5351A-B-GTR and AD8310ARMZ-REEL7 both show 0 in stock at DigiKey (2,500 expected 22-Dec-2026 and 1,000 expected 21-Jan-2027 respectively; AD8307ARZ has 1,214 in stock);
and the SN74CB3Q3253 passive mixer (the R2 proposal) is **not usable as a 121 MHz mixer** (see "A correction to the earlier R2 entry"). R2 is dropped. The manufacturer lifecycle pages for the Si5351, AD8310 and AD8307 were not readable, so their status rests on DigiKey alone.

| Part | Finding (datasheet) | Consequence |
|---|---|---|
| **PGA103** (TI / Burr-Brown) | Programmable-gain instrumentation amplifier. -3 dB bandwidth 1.5 MHz (gain 1), 750 kHz (10), 250 kHz (100). Supply +/-4.5 to +/-18 V. | Cannot work at 121.5 MHz, at an 18 or 30 MHz IF, or on a 3.3 V rail. |
| **LM386** | Supply 4-12 V (N-4: 5-18 V), 4 mA quiescent, no shutdown pin, rated 0 to 70 C. | Does not run from the 3.3 V rail. Use the PAM8302A already in the BOM. |
| **ESP32-C6** | 14 mA idle and 19 mA running at 80 MHz with peripheral clocks off (datasheet). ADC: INL +/-10 LSB, DNL -8/+12 LSB, and chip revisions v0.0/v0.1 lose the lowest 4 ADC bits (errata ADC-1477). | About 40x the active current of the STM32U083 (0.4 mA at 8 MHz, from the script's 52 uA/MHz datasheet figure with an assumed 8 MHz clock, so the ratio is approximate; the U083 is not buyable and the project MCU is now the STM32U073KCU6, see `reassessment.md`) and a weak ADC for a log-detector RSSI. `architecture.md` decision 11 already rejects ESP32. |

The collaborator probably meant the **Mini-Circuits PGA-103+**, an RF amplifier (this is an inference to confirm with them). It works at VHF
(about 22 dB gain, 0.5 dB noise figure at 0.4 GHz, an analyst's datasheet read not re-checked on 2026-12-13) but draws **60 mA at 3 V and 97 mA at 5 V** (same source).
The battery hours previously quoted for it were deleted (see Battery).

## Battery
The hours quoted in earlier versions of this document (about 15 h for a corrected all-3.3 V R3, 9-10 h or about 11-15 h with the PGA-103+, and earlier hours for R1) were **deleted**: the R3 loads they relied on were not found in `tools/power_budget.py` when this was edited, so they cannot be reproduced.
Current figures are the output of `python3 -I tools/power_budget.py` (alkaline, room temperature, normal audio 20 mW, 85% converter efficiency, 85% derate; model outputs, not measurements):
- **R3m** on 2 x AA: about 22-27 h (26.5 h at 5 mA IF amplifier, 22.2 h at 15 mA; script section "R3m paper fallback"), with the Si5351 at 30 mA (22 mA core plus 8 mA drive), AD8310 8 mA, no LNA, Si4732 removed. The IF amplifier has no named part, so this range is open.
  The Si5351 output current is only specified up to 100 MHz in its datasheet and is unmeasured at 143 MHz.
- **R1** on 2 x AA: 37.9-50.5 h with no LNA (LO plus drive 12 down to 3 mA), 22.4-26.3 h with an SPF5043Z at 3 V (script output, "2xAA alkaline" table).
- Adding the PGA-103+ (60 mA at 3 V per the analyst's read) to any of these would lower the figures; no hours are quoted for it.

So R3m is below 24 h at 15 mA of IF amplifier and only just above it at 5 mA (26.5 h), and is not better than R1 on power. The 24 h figure itself is a proposal in `research/04` section 3.3, not an owner requirement (`reassessment.md`, owner decision 2).
Because battery life is a top priority, R3 is the worse choice on power.

## What is good in it
- Fixed crystal IF filter: selectivity and image rejection do not depend on an AGC or a 6 kHz IC filter, which are R1's biggest unknowns.
- Si5351 LO: switching between 121.500 and 121.375 MHz is one retune of 125 kHz.
- Log detector: roughly 90-95 dB of range removes most of the switched-attenuator and auto-range complexity.
- Accuracy: the bearing-accuracy ranking is **not established**. A log detector plus crystal filter plausibly gives a better RSSI than R1, but there is no bench data for either.

## Part substitutions if R3 is pursued ("modified R3", a bench alternative to R1)
- Replace the PGA103 with no RF amplifier. If an LNA is wanted, the **SPF5043Z** is the only one with datasheet figures at 100 MHz (22.6 dB gain, 0.6 dB NF at 3 V, 25 mA, per the receiver track's read; see `reassessment.md`).
  The **TSY-13LNB+** (7.7 mA at 2.7 V from an LDO, noise figure about 1.2 dB (proposal, unverified; not in `reassessment.md`), with a bypass state) is only an unverified bench footprint: its gain is quoted at 0.5 GHz only (14.7 dB), performance at 121.5 MHz is unverified, and the 2.5-2.9 V LDO is not named or lifecycle-checked.
- Replace the LM386 with the **PAM8302A**.
- Replace the ESP32-C6 with the **STM32U073KCU6** (the U083 is not buyable) or another non-radio MCU.
- Prefer the **AD8310** over the AD8307 (buffered output, true 0.05 uA shutdown, 95 dB range, swing designed for 2.7 V). The AD8307 output swing at 3.3 V is unverified.
  Stock (DigiKey, 2026-12-13): AD8310ARMZ-REEL7 is 0 (1,000 expected 21-Jan-2027, 10 weeks); AD8307ARZ is 1,214 (13 weeks), so the AD8307 is the only one buyable today.
- Use the **ADE-1L+** (needs +3 dBm LO) behind a pad and low-pass filter if the Si5351 is the LO. The Si5351 RF level into the mixer is unmeasured (+10.4 dBm is ideal-source arithmetic only).
- Add the **IF gain the proposal omits**, about 30-55 dB, between the crystal filter and the detector. Its current is an assumption and **no part has been selected**.
- Use a **12-16 kHz** 3-crystal filter: an LO error of 20 ppm is 1.8-3.0 kHz (about 2.9 kHz at a 142.9 MHz LO), so a few-kHz filter would lose the signal. A TCXO or a calibration step is needed.
  The only IF with a verified in-stock crystal filter is **21.4 MHz**: ECS-96SMF21A15 (15 kHz, 1,240 in stock, 24 weeks) and the wider ECS-96SMF21A30 (30 kHz, 2,863, 27 weeks), DigiKey 'Active' (second-hand, ECS pages unread). For 18 or 30 MHz no crystal filter was verified.

## Supradyne question (corrected)
**Correction:** the first answer in this evaluation treated "supradyne" as "IF above the signal" (up-conversion) and concluded it needs a second conversion. The collaborator says it means
**LO = RF + IF** (local oscillator above the signal). That matches "injection supérieure" on French Wikipedia (the LO is above the received frequency), but the word "supradyne" itself was not confirmed in a source, so treat the term as unconfirmed. Under their definition their proposal is a single conversion with a high-side LO, which is
the case already computed, and the "second conversion" objection does not apply to it (it applied only to an IF above 121.5 MHz).

With IF 18-30 MHz the image is 2 x IF away from the signal in either case, so the distance is the same for high-side and low-side injection:

| IF | LO (RF + IF, supradyne) | Image (RF + 2 IF) | LO (RF - IF, infradyne) | Image (RF - 2 IF) |
|---|---|---|---|---|
| 18 MHz | 139.5 MHz | 157.5 MHz | 103.5 MHz | 85.5 MHz |
| 30 MHz | 151.5 MHz | 181.5 MHz | 91.5 MHz | 61.5 MHz |

- Image rejection from two ideal tuned circuits of loaded Q 30 is about 48 dB (IF 18) and 56 dB (IF 30) for the high-side images, estimated, not measured; realistic is 40-50 dB.
  So at these IFs the benefit is modest (images are only 36-60 MHz away), which agrees with the collaborator's remark that it does not do as much as a large IF would.
- What high-side buys is a different **interference environment**, not more distance: the low-side LO (103.5 or 91.5 MHz) and images (85.5 or 61.5 MHz) sit in or next to the FM broadcast band, while the high-side
  LO and image sit above the band. What transmits at 157.5 MHz (marine VHF) and 181.5 MHz (probably the DAB / TV band III region) is from memory and **unverified**.
- Costs of high-side: the Si5351 must make 139.5 MHz (IF 18) or 151.5 MHz (IF 30). 151.5 MHz is above the 150 MHz divide-by-4 boundary, outside the jitter-characterised range; 139.5 MHz is below it.
  A half-IF response at 136.5 MHz (IF 30) falls in the airband and is only about 30 dB down with a 5 MHz-wide 2-pole preselector. The ADE-1 datasheet has no spur table.
- So IF 18 MHz high-side (LO 139.5 MHz) looks safer for the LO, and IF 30 MHz gives more image rejection. **Not settled on paper:** measure.

**Si5351 rule for LO frequencies above 112.5 MHz** (from the verifier's fix list; the Si5351 datasheet was not re-read for this update):
- Outputs go up to 200 MHz; the VCO runs 600-900 MHz.
- 150-200 MHz needs an integer divide-by-4 (MSx_INT = 1).
- Only multisynths MS0-5 can make these frequencies.
- At most two unique frequencies above 112.5 MHz can be generated at once.

Worked cases: IF 30 MHz high-side (151.5 MHz) needs divide-by-4, so VCO = 4 x 151.5 = 606 MHz. The R3m choice (IF 21.4 MHz, LO 142.9 / 142.775 MHz) uses divide-by-6, VCO = 6 x 142.9 = 857.4 MHz, below the 150 MHz boundary.

**Half-IF spur frequencies** (RF = 121.5 MHz, RF +/- IF/2; arithmetic, the strength of each response is unmeasured):

| IF | High-side half-IF (RF + IF/2) | Low-side half-IF (RF - IF/2) |
|---|---|---|
| 18 MHz | 130.5 MHz | 112.5 MHz |
| 21.4 MHz | 132.2 MHz | 110.8 MHz |
| 30 MHz | 136.5 MHz | 106.5 MHz |
| 45.1 MHz (MK4 first IF) | 144.05 MHz | 98.95 MHz |

The high-side values at 130.5, 132.2 and 136.5 MHz are the three half-IF frequencies to survey on the bench for R3m and the other candidates. The 21.4 MHz low-side value (110.8 MHz) falls in the 108-112 MHz ILS localizer band
(Wikipedia; see `reassessment.md` headline 4, channel table not checked). The 45.1 MHz row is the MK4 first IF (V4.1/V4.2; V4.0 and earlier use 10.7 MHz) per `research/01-reference-design.md`; an earlier version used 45.45 MHz from the verifier's fix list, which research/01 and research/02 do not support.

## A correction to the earlier R2 entry
`architecture.md` listed the **SN74CBT3253** as the R2 passive mixer. Its datasheet specifies VCC 4-5.5 V (not 3.3 V) and 6-7 ns control-to-output delays, so it is
**not supported at 3.3 V or a 121 MHz LO**. The ADE-1L+ is the replacement mixer.

**Superseded by the reassessment (2026-12-13):** R2 was then re-proposed with the 2.3-3.6 V **SN74CB3Q3253**, and that part is not usable as a 121 MHz mixer either. On the receiver track's datasheet read,
the S-to-A propagation delay is 1.5-6.7 ns against a 4.1 ns half-period at 121 MHz, and the control-input dynamic current is 0.23 mA/MHz (about 28 mA at 121.5 MHz: 0.23 x 121.5 = 27.9).
With the Si5351 LO only 10 kHz from the beacon channel in low-IF, R2 is dropped (`reassessment.md`, "Claims the reviewer refuted or downgraded"). The earlier 954-piece stock figure belonged to the obsolete SN74CBT3253, not to the CB3Q3253.

## Measure before any PCB order
Si5351 level, spurs, current (including at 143 MHz) and phase noise into the real LO chain; ADE-1L+ conversion loss, LO drive and 2x2 spurs; crystal motional parameters and filter loss;
AD8310/AD8307 output swing at 3.3 V against the ADC; image rejection with a generator at the image frequency; the half-IF spurs listed above; rail current.
Open items: PGA-103+ is the collaborator's intended part (inference), 18/30 MHz crystal availability and type (only 21.4 MHz is verified in stock), the IF amplifier part and its current, hand-tuning a 3-crystal filter across 10-15 units, the 1.5 kohm filter termination matching, and all stock and prices (DigiKey snapshot 2026-12-13).
