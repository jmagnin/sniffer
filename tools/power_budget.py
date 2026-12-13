#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""YotasaweSniffer battery-life model (arithmetic only, NOT a measurement).

Every input carries a tag:
  DS      figure read from a datasheet by a research agent (see docs/research/03)
  ASSUME  our assumption: nothing was read or measured
  UNKNOWN no figure at all; the model sweeps a range instead of picking one

Run:  python3 tools/power_budget.py
"""

RAIL_V = 3.3

# (name, mA at 3.3 V, tag, note)
LOADS_FIXED = [
    ("Si4732 AM receive",         15.4, "DS",     "Si4730/31/34/35 AM mode table; Si4732 sheet itself not read"),
    ("STM32U083 run ~8 MHz",       0.4, "DS",     "52 uA/MHz x 8 MHz, BOM section 1; duty-cycled sleep ignored (pessimistic)"),
    ("Memory LCD (static+update)", 0.2, "ASSUME", "datasheet unreachable; Sharp memory LCDs are low power, figure unverified"),
    ("Down-converter mixer",       3.0, "ASSUME", "passive-switch mixer + drivers; not designed yet"),
    ("Fixed local oscillator",     3.0, "ASSUME", "100 MHz XO class; not selected yet"),
    ("PAM8302A idle (SHDN low)",   0.0, "DS",     "shutdown < 1 uA when MCU holds SHDN low"),
]

# Audio: PAM8302A awake Iq 4 mA [DS] + speaker power drawn from the rail.
PAM_AWAKE_MA = 4.0
SPEAKER_MW_BY_LEVEL = {"quiet 5 mW": 5.0, "normal 20 mW": 20.0, "loud 50 mW": 50.0}  # ASSUME
CLASS_D_EFF = 0.8   # ASSUME: amplifier efficiency into the speaker
AUDIO_DUTY = 0.7    # ASSUME: fraction of search time the tone is sounding

# LNA: UNKNOWN. SPF5043Z is the part the reference unit uses, but its bias
# current at our rail was not verified. Sweep it, because it can dominate.
LNA_MA_SWEEP = [0.0, 5.0, 15.0, 30.0, 60.0]

CONVERTER_EFF = 0.85  # ASSUME: buck-boost at ~20-40 mA; datasheet curves not read
CONVERTER_IQ_MA = 0.000075  # TPS63900 75 nA typ [DS], negligible

# Cell capacity to the 0.8 V/cell end point at LOW drain, typical alkaline. ASSUME.
CELL_AVG_V = 1.25  # ASSUME: average alkaline cell voltage over the discharge
PACK_WH = {  # Ah of ONE cell x (cells x average cell voltage), series pack
    "2xAA alkaline": 2.5 * 2 * CELL_AVG_V,
    "3xAA alkaline": 2.5 * 3 * CELL_AVG_V,
    "2xAAA alkaline": 1.0 * 2 * CELL_AVG_V,
    "3xAAA alkaline": 1.0 * 3 * CELL_AVG_V,
}
CAPACITY_DERATE = 0.85  # ASSUME: real cells give less than the low-drain figure


def rail_ma(lna_ma, speaker_mw):
    fixed = sum(ma for _, ma, _, _ in LOADS_FIXED)
    audio = AUDIO_DUTY * (PAM_AWAKE_MA + speaker_mw / CLASS_D_EFF / RAIL_V)
    return fixed + audio + lna_ma


def hours(pack_wh, rail_current_ma):
    p_rail_w = RAIL_V * rail_current_ma / 1000.0
    p_batt_w = p_rail_w / CONVERTER_EFF + CONVERTER_IQ_MA / 1000.0 * 2.5
    return pack_wh * CAPACITY_DERATE / p_batt_w


def main():
    print("Fixed rail loads (mA at 3.3 V):")
    for name, ma, tag, note in LOADS_FIXED:
        print(f"  {ma:5.1f}  [{tag:6}] {name}: {note}")
    print(f"  audio: duty {AUDIO_DUTY:.0%} x (PAM awake {PAM_AWAKE_MA} mA + speaker power / {CLASS_D_EFF} / {RAIL_V} V)")
    print(f"  converter efficiency {CONVERTER_EFF:.0%} [ASSUME], capacity derate {CAPACITY_DERATE:.0%} [ASSUME]\n")
    for pack, wh in PACK_WH.items():
        print(f"{pack}: {wh:.2f} Wh nominal (typical, unverified)")
        print("  LNA mA [UNKNOWN] | " + " | ".join(f"{k:>12}" for k in SPEAKER_MW_BY_LEVEL))
        for lna in LNA_MA_SWEEP:
            cells = []
            for mw in SPEAKER_MW_BY_LEVEL.values():
                i = rail_ma(lna, mw)
                cells.append(f"{hours(wh, i):7.0f} h/{i:4.0f}mA")
            print(f"  {lna:14.0f}   | " + " | ".join(cells))
        print()
    # What the LNA must NOT exceed to reach a 24 h target on 2xAAA, normal audio.
    for target in (24.0, 48.0):
        for pack, wh in PACK_WH.items():
            budget_ma = wh * CAPACITY_DERATE * CONVERTER_EFF / (RAIL_V * target / 1000.0)
            lna_max = budget_ma - rail_ma(0.0, SPEAKER_MW_BY_LEVEL["normal 20 mW"])
            print(f"{pack}: for {target:.0f} h at normal audio the whole rail may draw {budget_ma:.0f} mA -> LNA + other unknowns <= {lna_max:.0f} mA")


if __name__ == "__main__":
    main()
