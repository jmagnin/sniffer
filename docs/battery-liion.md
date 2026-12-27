# Battery: one protected 18650, charged at home (owner decisions 2026-12-27)

The owner chose a built-in rechargeable Li-ion cell, charged at home only, and asked to keep it simple. The simplest design: a **removable protected 18650**, charged in an **external charger**. No on-board charger, USB-C charge port, temperature-inhibit circuit or fuel gauge; a spare cell can be swapped in the field.
Research by a subagent; DigiKey US readings and datasheet text of 2026-12-27, **nothing bench-tested**. Several sites returned 403 or timed out (TME, Amphenol, Same Sky, Mouser, analog.com), so LCSC/JLCPCB listing status is unknown for every part and some "Active" values are DigiKey's, second-hand.

## Parts (lifecycle status as read at DigiKey)
| Role | Part | Status | Stock | Lead time | Price @1 / @10 (@70) |
|---|---|---|---|---|---|
| Baseline cell | Jauch **LI18650JLS HB 3.35AH PROTECTED** | Active | 1,429 | 28 wk | $15.95 / $13.26 ($11.35) |
| Holder (PCB mount) | MPD **BH-18650-PC-E** | Active | 990 + 4,000 factory | 20 wk | $2.50 / $2.07 |
| Holder (wired) | MPD **BH-18650-W** | Active | 2,691 + 500 factory | 20 wk | $3.64 / $3.02 |
| Backup cell (pouch, with protection, JST) | Jauch **LP523450JU+PCM+JST PHR-3 70MM** (950 mAh) | Active | 413 | 28 wk | $11.71 / $9.74 |
| Pouch with more margin | Adafruit 2011 (2000 mAh) | Active at DigiKey; adafruit.com shows out of stock | 7,204 | 18 wk | $12.50 |

Price at 15 pieces is not published; use the 10-piece tier, or the 70-piece tier if buying cells for units plus spares. Rejected: PKCELL ICR18650-2600 (protection and UN 38.3 not stated, marketplace listing), SparkFun 12895 and 13189 (protection not listed); Adafruit 1781 (protected, out of stock at adafruit.com).

## Protected 18650 (Jauch datasheet, read)
- 3,250 mAh min, 3,350 mAh typical at 0.2C; about 50 g; size up to 19 x 70.5 mm (the DigiKey page says 18.5 x 69.0 mm). Button top.
- Protection: overcharge detect 4.30 V +-0.05; **over-discharge detect 2.50 V +-0.10, release 2.90 V +-0.10**; over-current trip 7-15 A, PTC hold 5 A. Max discharge 5 A at +20 to +40 C; discharge range -20 to +55 C.
- Claims "YES" for UN 38.3 and IEC 62133-2 (maker's claims, no certificates seen). Delivery state of charge max 30 %. **DigiKey: "Air shipments of this product are unavailable"** (ground only).
- Home-charger limits: 0-45 C; at most 335 mA at 0-10 C and 670 mA at 10-20 C.

## Holder and sealing
- The MPD datasheet says the holder is "designed for use with protected 18650 batteries (PCB)" (read for the -PC-E variant); polypropylene UL94V-0, nickel-plated stainless contacts, vibration and shock tested. **It is open, not sealed.** Check that the 70.5 mm protected cell fits before ordering (internal length and contact travel not read).
- **No sealed or screw-cap 18650 holder was found** (the Bulgin catalogue lists sealed IP67 holders only for 1/2 AA, AA, C and D). So the battery door is a **gasketed printed door** over the open holder; its seal needs a spray test.

## Converter on one 3.0-4.2 V cell (TI datasheets, read)
| | TPS63900 (baseline) | TPS63802 (backup) |
|---|---|---|
| Recommended input | 1.8-5.5 V (6.3) | 1.3-5.5 V; start needs VI > 1.8 V (8.3) |
| UVLO | rising 1.75 V, hysteresis 100 mV, so falling about 1.65 V (6.5) | rising 1.7 V, falling 1.25 V once started (8.5, 9.3.4) |
| 3.3 V output current | > 400 mA for VI >= 2.0 V (features, 6.3) | 2 A for VI >= 2.3 V (features, 8.5) |
| Iq / shutdown | 75 nA / 60 nA (6.5) | 11 uA / 45 nA, true load disconnect (8.5, features) |
- Both are buck-boost, so a 3.0-4.2 V cell is inside the regulated range; at about 130 mA the margin is large. The exact input where 130 mA stops being deliverable is in curves the agent did not read (TPS63900 Fig. 8-2, TPS63802 Fig. 10-2).
- TPS63900 EN-low output state is still a bench test (no load-disconnect statement was found); TPS63802 has a documented load disconnect.

## Battery level and cutoff
- Divider: the repo's 2 x 470 kOhm with 100 nF still works on one cell (about 2.1 V at the pin at 4.2 V, about 4.5 uA drain, arithmetic). The STM32 VREFINT advice no longer applies (the converter holds 3.3 V until about 2 V). The ESP32-C6 ADC source-impedance limit and calibration were not read: bench-check the divider.
- **The converter keeps regulating down to about 1.65 V, so without firmware action the cell's protection would cut power abruptly at about 2.5 V.** Proposed thresholds (mine, to tune): warn at about 3.5 V, shut down at about 3.0 V. Measure under load, require several consecutive low readings, add hysteresis. Li-ion voltage is a rough gauge: record a discharge curve at 20 C and 0 C before fixing the numbers.

## Bench tests
Discharge to the cutoff at 20 C and at 0 C with the real load, 5 h target; divider accuracy on the ESP32-C6 ADC; converter behaviour at the cell's low end and with EN low; spray test of the battery door; cell fit in the holder.

## Safety and transport (only what the agent could cite)
- **Cell claims:** Jauch states UN 38.3 and IEC 62133-2 "YES" for its 18650 and its pouch cell. These are maker claims, no certificates seen. Delivery state of charge is max 30 %.
- **DigiKey** says of the Jauch 18650: "This product contains Lithium. Air shipments of this product are unavailable at this time." (ground only).
- **IATA 2026 lithium battery guidance** (https://www.iata.org/contentassets/05e6d8742b0047259bf3a700bc9d42b9/lithium-battery-guidance-document.pdf): spare cells packed by themselves (PI 965) must be at 30 % state of charge or less and cannot go on passenger aircraft without approval; batteries packed with equipment (PI 966) must be at 30 % or less; for batteries contained in equipment (PI 967) 30 % is "strongly recommended", not mandatory. The IATA lithium page says "spare batteries are not allowed in checked baggage".
- **EU Regulation 2023/1542** (https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32023R1542): Article 11(1) requires portable batteries to be "readily removable and replaceable by the end-user", and Article 96(2)(a) says Article 11 applies from 18 February 2027. **The removable 18650 design is consistent with that requirement**; whether units handed to volunteers count as "placed on the market" is unclear (not researched).
- **Not researched:** ADR road transport rules, and any cell certificates.

## Not done / open
The sealed door design; programming access with no USB-C port; which external charger to buy (generic Li-ion charger with 0-45 C charging).
