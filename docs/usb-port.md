# USB port: load and flash firmware

A USB port to **load and flash firmware**, not to charge (the cell is charged outside the unit, see `battery-liion.md`). For the prototype the dev board's own USB-C is used. Sources: ESP32-C6 datasheet v1.6, technical reference manual v1.2, the local ESP-IDF v5.5.7 docs, and DigiKey US pages read on 2026-12-27 (second-hand through a page reader; LCSC/JLCPCB status, Mouser and ESD capacitance **not read**). Nothing is bench-tested.

## Design
A standard USB-C 2.0 receptacle (GCT USB4105-GF-A) **inside the battery compartment**, under the gasketed battery door, so no extra seal is needed. **Data only**: D+/D- to the ESP32-C6's native USB-Serial/JTAG through 22/33 ohm series footprints, two 5.1 kOhm CC pull-downs (Rd, one per CC pin) so a USB-C host enumerates it, ST USBLC6-2SC6 ESD protection, and **VBUS left unconnected** (flashing needs the cell inserted and the unit powered). BOOT (GPIO9) and reset pads are reachable from the compartment.

## ESP32-C6 facts
- **Pins:** GPIO12 = D-, GPIO13 = D+ (ESP-IDF `usb-serial-jtag-console.rst`, datasheet Table 2-10). Full-speed, internal PHY, "very few or no external components" (TRM ch. 32.2). Espressif's checklist says to reserve series resistors (initial 22 or 33 ohm) and capacitors to ground close to the chip: put 22/33 ohm footprints and unpopulated capacitor footprints on the board. It also says D+ "will fluctuate between high and low" at power-up and recommends an external pull-up on D+, which is unresolved against the on-by-default internal pull-up: bench-check it.
- **No VBUS sensing:** the word "VBUS" appears 0 times in the datasheet and the TRM, and the internal D+ pull-up is on by default. So no VBUS sense is needed for enumeration. **That enumeration works with VBUS unwired is an inference, not an Espressif statement: confirm on the bench.**
- **Flashing:** `idf.py flash -p PORT` works with no extra tool; the controller enters download mode by itself from RTS/DTR. esptool needs `--after watchdog-reset` to leave download mode, because the peripheral only triggers a core reset (esptool troubleshooting page).
- **Recovery:** if firmware disables USB, reconfigures GPIO12/13 or enters deep sleep, "the device disappears from the system". Recovery is **GPIO9 low plus reset**; GPIO8 must be high (GPIO8 = GPIO9 = 0 is invalid, datasheet Table 3-3). Keep a BOOT pad or button on GPIO9 and a reset path reachable from the battery compartment; no large capacitor on GPIO9; light sleep can leave the host unable to re-enumerate.
- **The chip must be powered to enumerate.** If the POWER button gates the TPS63900, flashing needs the unit switched on.

## Parts (DigiKey US, 2026-12-27)
| Part | Role | Status text | Stock | Lead | Price @1 / @10 |
|---|---|---|---|---|---|
| GCT **USB4105-GF-A** | USB-C 2.0 receptacle, SMD + through-hole tabs, no IP | Active | 275,480 | 7 wk | $0.80 / $0.676 |
| ST **USBLC6-2SC6** | 2-channel ESD, SOT-23-6 (hand-solderable) | Active | 53,239 | 25 wk | $0.61 / $0.374 |
| TI **TPD4E05U06DQAR** | 4-channel ESD, 10-USON (alternative) | Active | 578,235 | 26 wk | $0.86 / $0.531 |
| GCT USB4730-GF-A | IP67 USB-C receptacle (alternative only; "Gasket not Included"; mated/unmated not stated) | Active | 9,729 | 8 wk | $1.76 / $1.499 |
| Amphenol LTW UC-00PFFT-QF7001 | IP67 USB receptacle (alternative only; USB version and mated/unmated not stated) | Active | 7,708 | 15 wk | $2.68 / $2.277 |

No USB-C sealing cap was found at DigiKey. The two IP67 connectors' datasheets were not read.

## Not used: VBUS powering the unit
Flashing with no cell would need a power-OR so USB can never back-charge the cell. Arithmetic with an assumed 0.3 V Schottky drop: 5.0 V - 0.3 V = about 4.7 V, which is 0.5 V above a full 4.2 V cell, so **one diode from VBUS to the cell node would charge the cell with no charger IC until the pack's 4.30 V overcharge protection trips: dangerous.** If ever needed, use two ideal diodes (TI LM66100DCKR, $0.41 @1, 28,719 in stock, no reverse current per its datasheet section 9.2.1); note that its 5.5 V maximum is thin against a USB-C VBUS that can reach 5.5 V.

## Bench tests
In `bench-plan.md` section G: enumeration with the cell in and the unit on, with no cell, and with POWER off; `idf.py flash` plus monitor (with `--after watchdog-reset`); flashing after the app disables USB, via the GPIO9 BOOT fallback; D+ level at power-up; an ESD gun on the port; the door spray test with the cable out; VBUS current into the unit (expect none).

## Open
Does POWER gate the chip during flashing? External D+ pull-up? JLCPCB availability of these parts is unknown.
