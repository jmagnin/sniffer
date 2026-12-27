#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""YotasaweSniffer runtime model (arithmetic only, NOT a measurement).

Requirement (owner): 4-5 h of consecutive sniffing, powered by one protected Li-ion 18650.

Every input carries a tag:
  DS      figure read from a datasheet by a research agent (see docs/bom.md, docs/battery-liion.md)
  ASSUME  our assumption: nothing was read or measured
  UNKNOWN no reliable figure; the model sweeps a range instead of picking one

Run:  python3 -I tools/power_budget.py
"""

import math

RAIL_V = 3.3

# ESP32-C6 supply current with the radio never started (datasheet Table 5-10, modem-sleep rows,
# 3.3 V, 25 C): 80 MHz running 19 mA (peripheral clocks off) / 30 mA (on); 160 MHz 27 / 38 mA.
ESP32_C6_MA = {"80 MHz, clocks on": 30.0, "160 MHz, clocks on": 38.0}
MCU_MA = ESP32_C6_MA["160 MHz, clocks on"]  # DS: the planning figure
DISPLAY_MA = 102.0  # DS x ASSUME: Newhaven NHD-1.5-240240AF-CSXP backlight 100 mA typ (83-120 mA about 3.0 V; datasheet read by a research agent) plus about 2 mA assumed for the panel and driver. Assumes a linear constant-current sink, so rail current equals LED current; a switching driver would change it (B1 measures the rail side); full brightness, no dimming

# (name, mA at 3.3 V, tag, note)
LOADS_FIXED = [
    ("Si4732 AM receive",      15.4, "DS",     "Si4730/31/34/35-D60 AM-mode table (sibling part); the Si4732-A10 has only a 2021 data short"),
    ("ESP32-C6 (160 MHz)",     MCU_MA, "DS",   "datasheet Table 5-10, radio never started, peripheral clocks on"),
    ("Display (colour TFT)",     DISPLAY_MA, "DS x ASSUME", "backlight 100 mA typ per the Newhaven NHD-1.5-240240AF-CSXP datasheet (baseline panel, not yet bought), full brightness"),
    ("Mixer ADE-1L+ (passive)", 0.0, "ASSUME", "a diode-ring mixer has no supply pin (physics); its cost is the LO drive below"),
    ("PAM8302A idle (SHDN low)", 0.0, "DS",    "shutdown < 1 uA when the MCU holds SHDN low"),
]

# Audio: PAM8302A awake Iq 4 mA [DS] + speaker power drawn from the rail.
PAM_AWAKE_MA = 4.0
SPEAKER_MW_BY_LEVEL = {"quiet 5 mW": 5.0, "normal 20 mW": 20.0, "loud 50 mW": 50.0}  # ASSUME
CLASS_D_EFF = 0.8   # ASSUME: amplifier efficiency into the speaker
AUDIO_DUTY = 0.7    # ASSUME: fraction of search time the tone is sounding

# 100 MHz local oscillator incl. the +3 dBm drive into the ADE-1L+. UNKNOWN: the SiT8008
# datasheet gives 3.8 mA typ / 4.5 mA max at 20 MHz only, and a +3 dBm drive into 50 ohm
# adds about 7 mA (arithmetic). Planning figure 8-12 mA.
LO_MA_SWEEP = [3.0, 8.0, 12.0]

# LNA scenarios (mA on the 3.3 V rail).
LNA_SCENARIOS = [
    ("none", 0.0),
    ("TSY-13LNB+ 2.7 V [DS; 121 MHz unverified; needs an LDO]", 7.7),
    ("SPF5043Z at 3 V [DS]", 25.0),
]

CONVERTER_EFF = 0.85  # ASSUME: TPS63900 curve read as about 87-94 % at 10-50 mA; 85 % is conservative
CONVERTER_IQ_MA = 0.000075  # TPS63900 75 nA typ [DS], negligible

# Jauch LI18650JLS HB 3.35AH PROTECTED: 3,250 mAh min / 3,350 mAh typical at 0.2C [DS]; the model
# uses the minimum. Average cell voltage is an ASSUME. The firmware shutdown near 3.0 V (the cell's
# own protection cuts at about 2.5 V) strands a little capacity: covered by the derating.
CELL_AH = 3.25
CELL_AVG_V = 3.6
PACK_WH = CELL_AH * CELL_AVG_V
CAPACITY_DERATE = 0.85  # ASSUME
COLD_CAPACITY_FACTOR = 0.7  # ASSUME: capacity at about 0 C, unverified (discharge range -20 to +55 C per the datasheet)
TARGET_H = 5.0
CONVERTER_MAX_MA = 400  # DS: TPS63900 features list, '> 400 mA for VI >= 2.0 V, VO = 3.3 V'; the 3.0-4.2 V cell range is above 2.0 V


def rail_ma(lo_ma, lna_ma, speaker_mw):
    fixed = sum(ma for _, ma, _, _ in LOADS_FIXED)
    audio = AUDIO_DUTY * (PAM_AWAKE_MA + speaker_mw / CLASS_D_EFF / RAIL_V)
    return fixed + lo_ma + audio + lna_ma


def hours(rail_current_ma):
    p_rail_w = RAIL_V * rail_current_ma / 1000.0
    p_batt_w = p_rail_w / CONVERTER_EFF + CONVERTER_IQ_MA / 1000.0 * 3.6
    return PACK_WH * CAPACITY_DERATE / p_batt_w


def main():
    mw = SPEAKER_MW_BY_LEVEL["normal 20 mW"]
    print(f"Cell: {CELL_AH} Ah x {CELL_AVG_V} V = {PACK_WH:.1f} Wh (assumed average voltage), derate {CAPACITY_DERATE:.0%}, converter {CONVERTER_EFF:.0%}")
    print("Fixed rail loads (mA at 3.3 V):")
    for name, ma, tag, note in LOADS_FIXED:
        print(f"  {ma:5.1f}  [{tag:6}] {name}: {note}")
    print(f"  LO incl. mixer drive [UNKNOWN]: swept {LO_MA_SWEEP} mA; audio duty {AUDIO_DUTY:.0%}\n")

    print("Hours at normal audio (20 mW), room temperature:")
    print(f"  {'LNA scenario':58} | " + " | ".join(f"LO {lo:4.0f} mA" for lo in LO_MA_SWEEP))
    for name, lna in LNA_SCENARIOS:
        cells = [f"{hours(rail_ma(lo, lna, mw)):6.1f} h" for lo in LO_MA_SWEEP]
        print(f"  {name:58.58} | " + " | ".join(f"{c:>10}" for c in cells))
    print()

    print(f"Requirement check: {TARGET_H:.0f} h of consecutive sniffing, rail current allowed, rounded DOWN:")
    base = rail_ma(0.0, 0.0, SPEAKER_MW_BY_LEVEL["normal 20 mW"])
    base_loud = rail_ma(0.0, 0.0, SPEAKER_MW_BY_LEVEL["loud 50 mW"])
    for label, factor, b in (("room temperature, normal audio", 1.0, base), ("0 C (capacity factor %.1f), loud audio" % COLD_CAPACITY_FACTOR, COLD_CAPACITY_FACTOR, base_loud)):
        budget = PACK_WH * CAPACITY_DERATE * factor * CONVERTER_EFF / (RAIL_V * TARGET_H / 1000.0)
        print(f"  {label}: energy-only ceiling, rail <= {math.floor(budget)} mA, so LO + LNA <= {math.floor(budget - b)} mA after the fixed loads and audio")
    print(f"  These ceilings count stored energy only. The usable current is also limited by what the converter can deliver: the TPS63900 datasheet features list '> {CONVERTER_MAX_MA} mA output current for VI >= 2.0 V, VO = 3.3 V' (load curves not read).")


if __name__ == "__main__":
    main()
