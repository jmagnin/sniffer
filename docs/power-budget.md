# Power budget (model, not a measurement)

Requirement: **4-5 h of consecutive sniffing** (owner). Power: one protected Li-ion 18650 (Jauch LI18650JLS HB 3.35AH PROTECTED) through a TPS63900 buck-boost to 3.3 V. Reproduce with `python3 -I tools/power_budget.py`.
Every input is tagged `DS` (datasheet, read by a research agent), `ASSUME` or `UNKNOWN`. **Nothing here has been measured.**

## Inputs
| Load | mA at 3.3 V | Tag | Note |
|---|---|---|---|
| Si4732 AM receive | 15.4 | DS (sibling part) | Si4730/31/34/35-D60 table; the Si4732-A10 has only a 2021 data short |
| ESP32-C6 at 160 MHz | 38 | DS | Table 5-10 (radio never started, peripheral clocks on); 30 mA at 80 MHz |
| Display (colour TFT) | 12 | DS x ASSUME | Waveshare's page gives 10 mA for the 1.3 in ST7789 backlight (second-hand) plus about 2 mA assumed; the product panel is not yet chosen |
| Mixer ADE-1L+ | 0 | ASSUME | passive diode ring, no supply pin; its cost is the LO drive |
| 100 MHz LO incl. +3 dBm drive | 3 / 8 / 12 | **UNKNOWN** | SiT8008 3.8 mA typ at 20 MHz only; +3 dBm into 50 ohm adds about 7 mA (arithmetic) |
| LNA | 0 / 7.7 / 25 | DS | none (default), TSY-13LNB+ (121 MHz unverified, needs an LDO), SPF5043Z at 3 V |
| PAM8302A | 4 awake, under 0.001 shutdown | DS | audio duty 70 % and 20 mW normal level are assumptions |
| Converter | 85 % efficiency | ASSUME | TPS63900 curve read as about 87-94 %; Iq 75 nA |
| Cell | 3.25 Ah (min) x 3.6 V = 11.7 Wh, derate 85 % | DS x ASSUME | average voltage assumed; shutdown near 3.0 V strands a little capacity (covered by the derate) |

## Result (hours, normal audio 20 mW, room temperature)
| LNA | LO 3 mA | LO 8 mA | LO 12 mA |
|---|---|---|---|
| none | 33.5 h | 31.4 h | 30.0 h |
| TSY-13LNB+ | 30.4 h | 28.7 h | 27.5 h |
| SPF5043Z | 25.2 h | 24.1 h | 23.2 h |

## Requirement check (5 h): energy-only ceilings
- Room temperature, normal audio: the rail may draw up to **512 mA**; after the fixed loads and audio, LO + LNA could take up to 438 mA.
- 0 C (capacity factor 0.7, **unverified**), loud audio (50 mW): rail up to **358 mA**; LO + LNA up to 277 mA.
- These are **energy-only** ceilings. The usable current is also limited by what the converter delivers: the TPS63900 datasheet features list "> 400 mA output current for VI >= 2.0 V, VO = 3.3 V" (load curves not read), which is below the 512 mA figure; the real limit is the lower of the two.
- The design needs about 60-130 mA, so the requirement has a large margin on paper. **Not modelled:** cold capacity (the discharge range is -20 to +55 C per the datasheet), rate-dependent capacity loss, self-discharge, the battery divider drain (a few uA) and the LNA/attenuator control currents. The 5 h discharge test at room temperature and at 0 C (`bench-plan.md`) is what decides.
