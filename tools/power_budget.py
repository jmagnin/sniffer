#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""YotasaweSniffer battery-life model (arithmetic only, NOT a measurement).

Every input carries a tag:
  DS      figure read from a datasheet by a research agent (see docs/reassessment.md)
  ASSUME  our assumption: nothing was read or measured
  UNKNOWN no reliable figure; the model sweeps a range instead of picking one

Run:  python3 -I tools/power_budget.py
"""

import math

RAIL_V = 3.3

# (name, mA at 3.3 V, tag, note)
MCU_MA = 0.4  # DS x ASSUME: shared by the R1 and R3m models so a bench measurement updates both
LCD_MA = 0.2  # ASSUME: shared likewise

LOADS_FIXED = [
    ("Si4732 AM receive",         15.4, "DS",     "Si4730/31/34/35-D60 AM-mode table (sibling part); the Si4732-A10 has only a 2021 data short"),
    ("MCU run ~8 MHz",             MCU_MA, "DS x ASSUME", "52 uA/MHz is the STM32U083 datasheet figure, 8 MHz and U073/U031 equivalence are assumptions; sleep duty ignored (pessimistic)"),
    ("Memory LCD (static+update)", LCD_MA, "ASSUME", "margin; Sharp spec LD-26X06A says 12 uW typ / 50 uW at 1 Hz, a live bar updates faster (unmeasured)"),
    ("Mixer ADE-1L+ (passive)",    0.0, "ASSUME", "a diode-ring mixer has no supply pin (physics); its datasheet was not readable; its cost is the LO drive below"),
    ("PAM8302A idle (SHDN low)",   0.0, "DS",     "shutdown < 1 uA when the MCU holds SHDN low"),
]

# Audio: PAM8302A awake Iq 4 mA [DS] + speaker power drawn from the rail.
PAM_AWAKE_MA = 4.0
SPEAKER_MW_BY_LEVEL = {"quiet 5 mW": 5.0, "normal 20 mW": 20.0, "loud 50 mW": 50.0}  # ASSUME
CLASS_D_EFF = 0.8   # ASSUME: amplifier efficiency into the speaker
AUDIO_DUTY = 0.7    # ASSUME: fraction of search time the tone is sounding

# 100 MHz local oscillator incl. the +3 dBm drive into the ADE-1L+. UNKNOWN: the SiT8008
# datasheet gives 3.8 mA typ / 4.5 mA max at 20 MHz only, its 100 MHz plot was not read
# numerically, and a +3 dBm drive into 50 ohm adds about 7 mA (arithmetic). Review tracks
# used 3, 4.5, 5.5 and 8 mA; the reviewer's planning figure is 8-12 mA.
LO_MA_SWEEP = [3.0, 8.0, 12.0]

# LNA scenarios (mA on the 3.3 V rail).
LNA_SCENARIOS = [
    ("none (default, prototype 1)", 0.0),
    ("TSY-13LNB+ 2.7 V [DS; 121 MHz unverified; needs an LDO]", 7.7),
    ("SPF5043Z at 3 V [DS, track's read]", 25.0),
    ("SPF5043Z at 5 V [DS] (overstates 3.3 V)", 46.0),
]

CONVERTER_EFF = 0.85  # ASSUME: TPS63900 curve read as about 87-94 % at 10-50 mA; 85 % is conservative
CONVERTER_IQ_MA = 0.000075  # TPS63900 75 nA typ [DS], negligible

CELL_AVG_V = 1.25  # ASSUME: average alkaline cell voltage over the discharge
PACK_WH = {  # Ah of ONE cell x (cells x average cell voltage), series pack, capacity to 0.8 V/cell. ASSUME
    "2xAA alkaline": 2.5 * 2 * CELL_AVG_V,
    "3xAA alkaline": 2.5 * 3 * CELL_AVG_V,
    "2xAAA alkaline": 1.0 * 2 * CELL_AVG_V,
}
COLD_CAPACITY_FACTOR = 0.7  # ASSUME: alkaline capacity at about 0 C (Duracell chart suggests about -30 %, unverified)
CAPACITY_DERATE = 0.85  # ASSUME: real cells give less than the low-drain figure
# Stranded capacity (not modelled): shutdown at 1.9 V pack and converter UVLO near 1.65 V stop use above 0.8 V/cell.
# Not modelled: cold, self-discharge, battery-divider drain (about 19-57 uA), LNA/attenuator control currents.


def rail_ma(lo_ma, lna_ma, speaker_mw):
    fixed = sum(ma for _, ma, _, _ in LOADS_FIXED)
    audio = AUDIO_DUTY * (PAM_AWAKE_MA + speaker_mw / CLASS_D_EFF / RAIL_V)
    return fixed + lo_ma + audio + lna_ma


def hours(pack_wh, rail_current_ma):
    p_rail_w = RAIL_V * rail_current_ma / 1000.0
    p_batt_w = p_rail_w / CONVERTER_EFF + CONVERTER_IQ_MA / 1000.0 * 2.5
    return pack_wh * CAPACITY_DERATE / p_batt_w


# R3m (paper fallback): ADE-1L+, Si5351 LO at 143 MHz, 21.4 MHz crystal filter, IF amp, AD8310; no Si4732.
# Si5351 22 mA core (3 outputs, datasheet) + about 8 mA drive (arithmetic); AD8310 8 mA typ (datasheet);
# the IF amplifier has NO selected part, so its current is swept. Reviewer's runs: 22-27 h on 2 x AA.
R3M_LOADS = [
    ("Si5351 core + one 143 MHz output", 30.0, "DS x ASSUME"),
    ("AD8310 log detector",               8.0, "DS"),
    ("MCU + LCD",                         MCU_MA + LCD_MA, "DS x ASSUME"),
]
R3M_IF_AMP_SWEEP = [5.0, 15.0]


def r3m_rail_ma(if_amp_ma, speaker_mw):
    audio = AUDIO_DUTY * (PAM_AWAKE_MA + speaker_mw / CLASS_D_EFF / RAIL_V)
    return sum(ma for _, ma, _ in R3M_LOADS) + if_amp_ma + audio


def main():
    print("Fixed rail loads (mA at 3.3 V):")
    for name, ma, tag, note in LOADS_FIXED:
        print(f"  {ma:5.1f}  [{tag:6}] {name}: {note}")
    print(f"  LO incl. mixer drive [UNKNOWN]: swept {LO_MA_SWEEP} mA")
    print(f"  audio: duty {AUDIO_DUTY:.0%} x (PAM awake {PAM_AWAKE_MA} mA + speaker power / {CLASS_D_EFF} / {RAIL_V} V)")
    print(f"  converter efficiency {CONVERTER_EFF:.0%} [ASSUME], capacity derate {CAPACITY_DERATE:.0%} [ASSUME]\n")
    mw = SPEAKER_MW_BY_LEVEL["normal 20 mW"]
    for pack, wh in PACK_WH.items():
        print(f"{pack}: {wh:.2f} Wh nominal (typical, unverified); hours at normal audio (20 mW), alkaline, room temperature")
        print(f"  {'LNA scenario':58} | " + " | ".join(f"LO {lo:4.0f} mA" for lo in LO_MA_SWEEP))
        for name, lna in LNA_SCENARIOS:
            cells = [f"{hours(wh, rail_ma(lo, lna, mw)):6.1f} h" for lo in LO_MA_SWEEP]
            print(f"  {name:58.58} | " + " | ".join(f"{c:>10}" for c in cells))
        print()
    print("R3m paper fallback (no Si4732, IF amp has no part: swept), 2xAA alkaline, normal audio:")
    for amp in R3M_IF_AMP_SWEEP:
        print(f"  IF amp {amp:4.0f} mA -> rail {r3m_rail_ma(amp, mw):5.1f} mA -> {hours(PACK_WH['2xAA alkaline'], r3m_rail_ma(amp, mw)):5.1f} h")
    print()
    # Owner requirement (2026-12-27): 4-5 h of consecutive sniffing. 24/48 h below are the superseded proposal.
    print("Requirement check: 5 h consecutive sniffing, rail current allowed (LO + LNA = rail minus the fixed loads and audio), rounded DOWN:")
    for pack, wh in PACK_WH.items():
        row = []
        for label, factor, speaker in (("room, normal audio", 1.0, "normal 20 mW"), ("cold 0 C, loud audio", COLD_CAPACITY_FACTOR, "loud 50 mW")):
            base_s = rail_ma(0.0, 0.0, SPEAKER_MW_BY_LEVEL[speaker])
            budget = wh * CAPACITY_DERATE * factor * CONVERTER_EFF / (RAIL_V * 5.0 / 1000.0)
            row.append(f"{label}: rail <= {math.floor(budget)} mA, LO + LNA <= {math.floor(budget - base_s)} mA")
        print(f"  {pack:16} " + " | ".join(row))
    print()
    print("(Former 24/48 h proposal, superseded by the 4-5 h requirement:)")
    # Whole-rail budget needed for a target, and what is left for the LO plus LNA.
    base = rail_ma(0.0, 0.0, mw)
    for target in (24.0, 48.0):
        for pack in ("2xAA alkaline", "3xAA alkaline"):
            wh = PACK_WH[pack]
            budget = wh * CAPACITY_DERATE * CONVERTER_EFF / (RAIL_V * target / 1000.0)
            loud = rail_ma(0.0, 0.0, SPEAKER_MW_BY_LEVEL["loud 50 mW"])
            print(f"{pack}: {target:.0f} h (alkaline, room temperature) allows {math.floor(budget)} mA on the rail -> LO + LNA <= {math.floor(budget - base)} mA at normal audio, <= {math.floor(budget - loud)} mA at loud audio (50 mW); limits rounded DOWN")


if __name__ == "__main__":
    main()
