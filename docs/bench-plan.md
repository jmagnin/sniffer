# Bench and field plan: turning the proposal into measurements

Nothing in `architecture.md` or `power-budget.md` is validated until these are done. Each step says what number it produces,
which doc or constant it replaces, and the pass/fail criterion. Equipment: a 121 MHz-capable signal generator with AM and
a calibrated step attenuator (or a lab attenuator), a bench supply with current logging (or a USB power meter on a 3.3 V rail),
a multimeter, an oscilloscope, and an Si4732 dev board.

## A. Receiver (R1) bench test, before any PCB order
| # | Measurement | Produces | Replaces | Pass criterion |
|---|---|---|---|---|
| A1 | Feed 121.500 MHz AM (30 % modulation, 1 kHz) through the mixer and a fixed 100 MHz oscillator into the Si4732 tuned at 21.500 MHz. Step the generator from -120 to -10 dBm in 5 dB steps. | RSSI vs input level, and where the Si4732 AGC flattens it | `AutoRangeConfig.low_db/high_db` placeholders (20/55 dB) | A window of at least 35 dB where RSSI is monotonic and within about 1 dB per 1 dB |
| A2 | Repeat at 121.375 MHz (retune the Si4732 to 21.375 MHz) | Per-channel level offset | Per-channel loss table | Difference between channels under 1 dB, or stored as an offset |
| A3 | Measure the retune time and the first valid RSSI after a 125 kHz retune | Retune and settle time | `AutoRangeConfig.settle_ms`, channel mute time | Settle time known |
| A4 | Inject a carrier at 78.5 MHz and at 21.5 MHz directly (image and IF feedthrough), then listen for HF broadcast pickup with the antenna connected | Image rejection and IF feedthrough | Risk 1 in `architecture.md` | Image and feedthrough at least 60 dB below the wanted channel (target; confirm what is needed) |
| A5 | Sweep the carrier +/- 10 kHz around each channel | Whether the Si4732 6 kHz channel filter attenuates a drifting ELT | Risk 2 (ELT tolerance +/- 6 kHz is from Wikipedia only) | Level drop at +/- 6 kHz under 3 dB, or a firmware fine-tune/search is needed |
| A6 | Switched attenuator: measure the insertion loss of every step at both channels | Loss table | `AutoRange::set_loss_table()` per unit and channel | Each step within 1 dB of nominal, or the measured table is installed |

If A1 fails (window under about 25 dB, or the AGC makes RSSI useless), build fallback R2 (discrete chain, Si5351 + AD8310) and repeat.

## B. Power measurements
| # | Measurement | Replaces |
|---|---|---|
| B1 | Current of each block at 3.3 V: Si4732, mixer, oscillator, LNA, LCD, MCU, PAM8302A idle and at three audio levels | Every `ASSUME`/`UNKNOWN` row in `tools/power_budget.py` |
| B2 | Converter efficiency at the measured load, at 3.6 V, 2.4 V and 1.9 V pack | `CONVERTER_EFF` (85 % assumed) |
| B3 | Real discharge of 2 x AA alkaline at room temperature and at 0 degrees C (freezer), logging time to the low-battery threshold | Capacity and derating assumptions, and a cold-weather figure |
| B4 | Battery-sense divider: confirm the low-battery warning and shutdown thresholds trigger | Battery thresholds in the BOM |

**Gate:** if B1 shows LNA plus other unknowns above about 27 mA, the 24 h target is not met at normal audio (see `power-budget.md`).

## C. Signal and detector
| # | Measurement | Replaces |
|---|---|---|
| C1 | Record the demodulated audio of a real ELT test beacon and of a 121.375 MHz exercise beacon (with the organiser's consent; never transmit on 121.500 without coordination with the authority) | `SweepConfig` placeholders (sweep range, rate, jitter) |
| C2 | Run the recordings through `SweepLabeller` on the laptop (host tests can load a text file of tone estimates) | Whether the labeller confirms real beacons and rejects voice and music |
| C3 | AGC pumping: check whether the receiver AGC ripples RSSI at the 2-4 Hz sweep rate | RSSI filter time constants |

## D. Field accuracy (the number the project is judged on)
1. Place a beacon at a surveyed point with a known position, in open ground, at 100 m, 300 m and 1 km.
2. At each distance, three operators take bearings with the Yagi, 10 bearings each, from points on a circle around the beacon.
3. Log each bearing error against the true bearing (compass or GNSS reference).
4. Report mean, standard deviation and worst case, plus the same in light woodland and next to a building (reflections).

**Pass criterion:** to be agreed with the SATER users. Until then there is no accuracy figure, and `architecture.md` should not claim one.
The Wikipedia figure of 2-10 degrees rms is for professional systems and is not a promise for this device.

## E. Mechanical and sealing
Immersion/spray test of a prototype case with the battery door, BNC, switch and button caps fitted, against an IP rating the users
need (none verified yet for any chosen part). Check cells + display + speaker fit the enclosure depth.
