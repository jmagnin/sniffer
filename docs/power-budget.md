# Power budget (model, not a measurement)

> **Requirement changed 2026-12-27:** the owner needs only **4-5 h of consecutive sniffing**; power consumption is no longer a big deal. The 24 h discussion below is the earlier proposal. See the new section 'Requirement check' at the end.

Reproduce with `python3 -I tools/power_budget.py`. Every input is tagged `DS` (read from a datasheet by a research agent, second-hand to me), `ASSUME` (our assumption) or `UNKNOWN` (swept).
**Nothing here has been measured.** Real battery life needs a prototype on a current meter. This version replaces the earlier table that swept the LNA from 0 to 60 mA: the reassessment found real LNA figures and showed the
LO current is the weakest input.

## Inputs
| Load | mA at 3.3 V | Tag | Note |
|---|---|---|---|
| Si4732 AM receive | 15.4 | DS (sibling) | Si4730/31/34/35-D60 table. The Si4732-A10 has only a 2021 data short. |
| MCU run at 8 MHz | 0.4 | DS x ASSUME | 52 uA/MHz is the STM32U083 datasheet figure; 8 MHz and U073/U031 equivalence are assumptions. |
| Memory LCD | 0.2 | ASSUME | Margin; Sharp spec LD-26X06A says 12 uW typ / 50 uW at 1 Hz. A live bar updates faster. |
| Mixer ADE-1L+ | 0 | ASSUME | A diode-ring mixer has no supply pin; its datasheet was not readable. Its cost is the LO drive. |
| 100 MHz LO incl. +3 dBm drive | 3 / 8 / 12 | **UNKNOWN** | SiT8008 3.8 mA typ at 20 MHz only; +3 dBm into 50 ohm adds about 7 mA (arithmetic). Planning figure 8-12 mA. |
| LNA | see below | DS / UNKNOWN | Default is **unpopulated**. |
| PAM8302A | 4 awake, under 0.001 in shutdown | DS | Audio duty 70 % and 20 mW normal level are assumptions. |
| TPS63900 | efficiency 85 %, Iq 75 nA | ASSUME / DS | Curve read as 87-94 % at 10-50 mA; 85 % is conservative. |
| Cells | AA 2.5 Ah, 1.25 V average | ASSUME | Capacity to 0.8 V per cell, 85 % derating. |

LNA figures: SPF5043Z 25 mA at 3 V and 46 mA at 5 V (datasheet, read by the receiver track; the 46 mA figure overstates the 3.3 V rail). TSY-13LNB+ 7.7 mA at 2.7 V (datasheet figure, **gain seen only at 0.5 GHz, 121 MHz
unverified**, and it needs an LDO from 3.3 V).

## Result (hours of continuous use, alkaline cells, room temperature, normal audio 20 mW)
| LNA | 2 x AA, LO 3 mA | 2 x AA, LO 8 mA | 2 x AA, LO 12 mA | 3 x AA, LO 8 mA |
|---|---|---|---|---|
| none (default) | 50.5 h | 42.6 h | 37.9 h | 63.9 h |
| TSY-13LNB+ (unverified at 121 MHz) | 39.3 h | 34.4 h | 31.2 h | 51.6 h |
| SPF5043Z at 3 V | 26.3 h | 24.0 h | 22.4 h | 35.9 h |
| SPF5043Z at 5 V (overstated) | 18.7 h | 17.5 h | 16.7 h | 26.3 h |

2 x AAA, no LNA: 20 h, 17 h and 15 h at LO 3, 8 and 12 mA: **unsupported**.

**R3m paper fallback** (no Si4732; Si5351 30 mA incl. drive, AD8310 8 mA; the IF amplifier has no selected part): **26.5 h** with a 5 mA IF amplifier and **22.2 h** with 15 mA, on 2 x AA (reproduce with the script).

## What this tells us
1. **The LNA is no longer unknown, and it matters.** A populated SPF5043Z puts 2 x AA at about 22-26 h, which is barely 24 h at room temperature. The default of no LNA gives about 38-50 h. Whether an LNA is needed for sensitivity is untested
   (the receiver track's argument that external noise dominates at 121.5 MHz is from memory of ITU-R P.372, unverified).
2. **The LO is the weakest number.** Tracks used 3, 4.5, 5.5 and 8 mA. Measure it first with the real pad and mixer.
3. **The Si4732 (about 15 mA) is the largest known load** and cannot be duty-cycled in the field.
4. **Budget for a 24 h target (alkaline, room temperature):** the rail may draw 57 mA on 2 x AA, so LO plus LNA must stay under about 32 mA at normal audio and about 24 mA at loud audio (50 mW); on 3 x AA the rail may draw 85 mA (LO plus LNA under 61 mA normal, 53 mA loud), all rounded down by the script.
   For 48 h, 2 x AA allows only 4 mA for LO plus LNA: 48 h is out of reach at the planning LO current of 8-12 mA, and reachable in the model only at the optimistic 3 mA LO with no LNA (50.5 h).
5. **24 h is a proposal in `research/04`, not an owner requirement.** The reference VK3YNG documents 3+ to 8+ h on alkaline. Confirm the target and the temperature.
6. **Cold:** alkaline capacity falls (the Duracell chart suggests about -30 % at 0 degrees C at 100 mA, unverified), and the display, the IP67 speaker and the Si4732 D60 sheet are rated to -20 C only. Not modelled.
7. **Stranded capacity (not modelled):** the 1.9 V pack shutdown and the converter UVLO near 1.65 V stop use above 0.8 V per cell.

The earlier estimate in `research/04-firmware-ux.md` (54-90 h) and the first version of this table (45 h with a zero-current LNA, LO at 3 mA) are superseded.

Not modelled: cold, self-discharge, the battery divider drain (about 19-57 uA) and the LNA/attenuator control currents. The reviewer's own run quoted slightly different hours (35-39 h with no LNA at LO 8-12 mA); the script above is the single source of truth for this repo.

## Requirement check: 5 h of consecutive sniffing (owner, 2026-12-27)
Rail current allowed for 5 h, rounded down (from `tools/power_budget.py`; alkaline cells, 85 % converter efficiency, 85 % derate; the cold case uses a 0.7 capacity factor, **unverified**, and loud audio 50 mW). "LO + LNA" is what is left after the Si4732, MCU, LCD and audio.

| Pack | Room temperature, normal audio | 0 C, loud audio |
|---|---|---|
| 2 x AA | rail 273 mA, LO + LNA up to 249 mA | rail 191 mA, LO + LNA up to 159 mA |
| 3 x AA | rail 410 mA, LO + LNA up to 386 mA | rail 287 mA, LO + LNA up to 255 mA |
| 2 x AAA | rail 109 mA, LO + LNA up to 85 mA | rail 76 mA, LO + LNA up to 44 mA |

- **2 x AA passes the modelled configurations:** R1 with an SPF5043Z, and R3m at about 52-62 mA (normal audio; 60-70 mA loud). A PGA-103+ at 3 V (60 mA, datasheet) added to R3m gives about 120-130 mA at loud audio, still under 191 mA; its 97 mA figure is at 5 V, needs a 5 V rail, and is **not modelled**.
- **2 x AAA:** the "LO + LNA" column excludes the Si4732, so it applies to R1 only. R1 with an SPF5043Z needs LO + LNA of about 37 mA against 44 mA allowed in the cold and loud case. R3m has no Si4732: its whole rail is about 60-70 mA at loud audio (`r3m_rail_ma`) against 76 mA, so the model does not rule it out either, and the margin is thin. Both need a discharge test.
- **Not modelled:** alkaline cells lose capacity at high drain (a pack current of about 0.3-0.4 A on 2 x AA is well above the low-drain figure), so treat the 2 x AA margins as smaller than they look and verify with a discharge test. Self-discharge, the divider drain and control currents are also excluded.
