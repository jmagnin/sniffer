# Power budget (model, not a measurement)

Reproduce with `python3 tools/power_budget.py`. Every input is tagged `DS` (read from a datasheet by a research agent),
`ASSUME` (our assumption) or `UNKNOWN` (swept). **Nothing here has been measured.** The real battery life needs a
prototype on a current meter.

## Inputs that are datasheet-backed
- Si4732 AM receive: about 15.4 mA (from the Si4730/31/34/35 family table; the Si4732 sheet itself was not read).
- STM32U083 run: 52 uA/MHz, so about 0.4 mA at 8 MHz.
- PAM8302A: 4 mA awake, under 1 uA in shutdown (the MCU holds SHDN low when no sound plays).
- TPS63900 buck-boost: 75 nA quiescent.

## Inputs that are assumptions
Memory LCD 0.2 mA, mixer 3 mA, fixed 100 MHz oscillator 3 mA, converter efficiency 85 %, class-D efficiency 80 %,
tone sounding 70 % of the time, alkaline capacity 2.5 Ah (AA) / 1.0 Ah (AAA) at about 2.5 V pack average, 85 % derating.

## Unknown, and it can dominate: the LNA bias current
The reference unit uses an SPF5043Z, but its bias current at our rail was not verified. The model sweeps 0 to 60 mA.

## Result (hours of continuous use)

| LNA bias | 2 x AA, quiet audio | 2 x AA, normal (20 mW) | 3 x AA, normal (20 mW) | 2 x AAA, normal (20 mW) | 3 x AAA, normal (20 mW) |
|---|---|---|---|---|---|
| 0 mA | 52 h | 45 h | 68 h | 18 h | 27 h |
| 15 mA | 33 h | 30 h | 46 h | 12 h | 18 h |
| 30 mA | 24 h | 23 h | 34 h | 9 h | 14 h |
| 60 mA | 16 h | 15 h | 23 h | 6 h | 9 h |

3 x AA gives +50 % over 2 x AA by construction (the model is linear in watt-hours). See `three-cell-evaluation.md` for the electrical and
mechanical consequences (lithium cells reach about 5.4 V, which sits at the TPS63900 input limit) and the open owner decisions.

## What this tells us
1. **Use AA, not AAA, as the baseline.** The fixed loads alone (22 mA) would last about 25 h on two AAA cells, and adding normal
   audio brings that to about 18 h even with a zero-current LNA. Two AA cells leave room.
2. **The Si4732 (about 15 mA) is the largest known load, and it cannot be duty-cycled in the field** because the operator
   listens and sweeps continuously. The levers are the LNA bias, audio level and the unknown mixer/oscillator draw.
3. **The LNA bias current decides how much margin exists.** For 2 x AA at *normal* audio and *room temperature*, LNA plus unknown
   extras must stay under about 27 mA to reach 24 h (about 19 mA at loud audio). That is a normal-profile limit, not a pass
   criterion for the firmware note's target (24 h of worst-case active search on alkaline in the cold, `research/04-firmware-ux.md`
   3.3), which would need a tighter limit once cold capacity loss is modelled. Measure it first on the bench.
4. **Audio level matters:** loud (50 mW) costs about 20 % of life against quiet (5 mW). A firmware level limit helps.
5. The earlier estimate in `research/04-firmware-ux.md` (about 54-90 h on 2 x AA including lithium, 31-51 h worst case) used a
   21.5 mA load and different pack assumptions. This model has a higher load (audio, mixer, oscillator, 85 % converter) and excludes
   lithium, so the two are not comparable. Replace both with measurements.

## Not covered
Cold-weather capacity loss, lithium cells, NiMH, self-discharge, and the LNA/attenuator control currents.
