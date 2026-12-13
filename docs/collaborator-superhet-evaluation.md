# Collaborator proposal ("R3"): evaluation

Proposal (French, from a collaborator of the owner): input stage with two coupled tuned circuits and a "PGA103" amplifier, ADE-1 mixer, 3-crystal IF
filter at 18 or 30 MHz, AD8307 detector, buffer and LM386 audio amplifier, Si5351 local oscillator driven by an ESP32-C6 that also reads the RSSI.
A follow-up remark: a supradyne mix would give better image rejection (supradyne taken as LO above the signal, LO = RF + IF; see the corrected section below).

Method: parts checked against datasheets by separate analysts, RF-architecture and power analyses, then an adversarial re-check of every claim.
Energy figures are model outputs (`tools/power_budget.py`), **not measurements**. Prices and stock are snapshots and are unverified.

## Verdict
**R3 as written should not be built, and it should not replace R1.** Its topology is sound (it is the VK3YNG's approach), but three parts fail on datasheet facts:

| Part | Finding (datasheet) | Consequence |
|---|---|---|
| **PGA103** (TI / Burr-Brown) | Programmable-gain instrumentation amplifier. -3 dB bandwidth 1.5 MHz (gain 1), 750 kHz (10), 250 kHz (100). Supply +/-4.5 to +/-18 V. | Cannot work at 121.5 MHz, at an 18 or 30 MHz IF, or on a 3.3 V rail. |
| **LM386** | Supply 4-12 V (N-4: 5-18 V), 4 mA quiescent, no shutdown pin, rated 0 to 70 C. | Does not run from the 3.3 V rail. Use the PAM8302A already in the BOM. |
| **ESP32-C6** | 14 mA idle and 19 mA running at 80 MHz with peripheral clocks off (datasheet). ADC: INL +/-10 LSB, DNL -8/+12 LSB, and chip revisions v0.0/v0.1 lose the lowest 4 ADC bits (errata ADC-1477). | About 40x the active current of the STM32U083 (0.4 mA at 8 MHz) and a weak ADC for a log-detector RSSI. `architecture.md` decision 11 already rejects ESP32. |

The collaborator probably meant the **Mini-Circuits PGA-103+**, an RF amplifier (this is an inference to confirm with them). It works at VHF
(about 22 dB gain, 0.5 dB noise figure at 0.4 GHz) but draws **60 mA at 3 V and 97 mA at 5 V**, which the power model turns into about 15 h or 11 h on 2 x AA.

## Battery
A corrected all-3.3 V R3 gives about **15 h on 2 x AA** in the model, against about 45 h for R1 with a zero-current LNA (and about 36 h with a 7.7 mA LNA).
With the PGA-103+ it is about 9-10 h. The Si5351 load current and the IF amplifier current are assumptions. **No R3 variant checked reaches 24 h on 2 x AA.**
Because battery life is a top priority, R3 is the worse choice on power.

## What is good in it
- Fixed crystal IF filter: selectivity and image rejection do not depend on an AGC or a 6 kHz IC filter, which are R1's biggest unknowns.
- Si5351 LO: switching between 121.500 and 121.375 MHz is one retune of 125 kHz.
- Log detector: roughly 90-95 dB of range removes most of the switched-attenuator and auto-range complexity.
- Accuracy: the bearing-accuracy ranking is **not established**. A log detector plus crystal filter plausibly gives a better RSSI than R1, but there is no bench data for either.

## Part substitutions if R3 is pursued ("modified R3", a bench alternative to R2)
- Replace the PGA103 with no RF amplifier, or the **TSY-13LNB+** (7.7 mA at 2.7 V from an LDO, about 15 dB gain, noise figure about 1.2 dB, with a bypass state that gives about a 15 dB step).
- Replace the LM386 with the **PAM8302A**.
- Replace the ESP32-C6 with the **STM32U083** or another non-radio MCU.
- Prefer the **AD8310** over the AD8307 (buffered output, true 0.05 uA shutdown, 95 dB range, swing designed for 2.7 V). The AD8307 output swing at 3.3 V is unverified.
- Use the **ADE-1L+** (needs +3 dBm LO) behind a pad and low-pass filter if the Si5351 is the LO. The Si5351 RF level into the mixer is unmeasured (+10.4 dBm is ideal-source arithmetic only).
- Add the **IF gain the proposal omits**, about 30-55 dB, between the crystal filter and the detector. Its current is an assumption.
- Use a **12-16 kHz** 3-crystal filter: an LO error of 20 ppm is 1.8-3.0 kHz, so a few-kHz filter would lose the signal. A TCXO or a calibration step is needed.

## Supradyne question (corrected)
**Correction:** my first answer treated "supradyne" as "IF above the signal" (up-conversion) and concluded it needs a second conversion. The collaborator says it means
**LO = RF + IF** (local oscillator above the signal). That matches "injection supérieure" on French Wikipedia (the LO is above the received frequency), but I could not
confirm the word "supradyne" itself in a source, so treat the term as unconfirmed. Under their definition their proposal is a single conversion with a high-side LO, which is
the case I had already computed, and the "second conversion" objection does not apply to it (it applied only to an IF above 121.5 MHz).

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

## A correction to my own R2
`architecture.md` listed the **SN74CBT3253** as the R2 passive mixer. Its datasheet specifies VCC 4-5.5 V (not 3.3 V) and 6-7 ns control-to-output delays, so it is
**not supported at 3.3 V or a 121 MHz LO**. Bench-prove it or replace it (the ADE-1L+ is the candidate).

## Measure before any PCB order
Si5351 level, spurs, current and phase noise into the real LO chain; ADE-1L+ conversion loss, LO drive and 2x2 spurs; crystal motional parameters and filter loss;
AD8310/AD8307 output swing at 3.3 V against the ADC; image rejection with a generator at the image frequency; rail current.
Open items: PGA-103+ is the collaborator's intended part (inference), 18/30 MHz crystal availability and type, hand-tuning a 3-crystal filter across 10-15 units, all stock and prices.
