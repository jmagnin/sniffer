# Power budget (model, not a measurement)

Requirement: **4-5 h of consecutive sniffing** (owner). Power: one protected Li-ion 18650 (Jauch LI18650JLS HB 3.35AH PROTECTED) through a TPS63900 buck-boost to 3.3 V. Reproduce with `python3 -I tools/power_budget.py`.
Every input is tagged `DS` (datasheet, read by a research agent), `ASSUME` or `UNKNOWN`. **Nothing here has been measured.**

## Inputs
| Load | mA at 3.3 V | Tag | Note |
|---|---|---|---|
| Si4732 AM receive | 15.4 | DS (sibling part) | Si4730/31/34/35-D60 table; the Si4732-A10 has only a 2021 data short |
| ESP32-C6 at 160 MHz | 38 | DS | Table 5-10 (radio never started, peripheral clocks on); 30 mA at 80 MHz |
| Display (colour TFT) | 102 | DS x ASSUME | baseline panel Newhaven NHD-1.5-240240AF-CSXP: backlight 100 mA typ (83-120 mA at about 3.0 V, datasheet read by a research agent) plus about 2 mA assumed; full brightness, no dimming; assumes a linear constant-current sink so the rail current equals the LED current (a switching driver would differ; B1 measures the rail side). The panel is not yet bought; the dev board's own backlight is about 10 mA (Waveshare page, second-hand) |
| Mixer ADE-1L+ | 0 | ASSUME | passive diode ring, no supply pin; its cost is the LO drive |
| 100 MHz LO incl. +3 dBm drive | 3 / 8 / 12 | **UNKNOWN** | SiT8008 3.8 mA typ at 20 MHz only; +3 dBm into 50 ohm adds about 7 mA (arithmetic) |
| LNA | 0 / 7.7 / 25 | DS | none (default), TSY-13LNB+ (121 MHz unverified, needs an LDO), SPF5043Z at 3 V |
| PAM8302A | 4 awake, under 0.001 shutdown | DS | audio duty 70 % and 20 mW normal level are assumptions |
| Converter | 85 % efficiency | ASSUME | TPS63900 curve read as about 87-94 %; Iq 75 nA |
| Cell | 3.25 Ah (min) x 3.6 V = 11.7 Wh, derate 85 % | DS x ASSUME | average voltage assumed; shutdown near 3.0 V strands a little capacity (covered by the derate) |

## Result (hours, normal audio 20 mW, room temperature)
| LNA | LO 3 mA | LO 8 mA | LO 12 mA |
|---|---|---|---|
| none | 15.4 h | 14.9 h | 14.6 h |
| TSY-13LNB+ | 14.7 h | 14.3 h | 14.0 h |
| SPF5043Z | 13.4 h | 13.0 h | 12.8 h |

## Requirement check (5 h): energy-only ceilings
- Room temperature, normal audio: the rail may draw up to **512 mA**; after the fixed loads and audio, LO + LNA could take up to 348 mA.
- 0 C (capacity factor 0.7, **unverified**), loud audio (50 mW): rail up to **358 mA**; LO + LNA up to 187 mA.
- These are **energy-only** ceilings. The usable current is also limited by what the converter delivers: the TPS63900 datasheet features list "> 400 mA output current for VI >= 2.0 V, VO = 3.3 V" (load curves not read), which is below the 512 mA figure; the real limit is the lower of the two.
- The design now needs about 170-200 mA (the 100 mA backlight is the largest load; dimming it saves most of that), so the requirement has a large margin on paper. **Not modelled:** cold capacity (the discharge range is -20 to +55 C per the datasheet), rate-dependent capacity loss, self-discharge, the battery divider drain (a few uA) and the LNA/attenuator control currents. The 5 h discharge test at room temperature and at 0 C (`bench-plan.md`) is what decides.
