# China-only sourcing (owner decision, 2026-12-27)

Every part is to be bought from a Chinese supplier (LCSC / JLCPCB first; Shenzhen panel makers for the display). `bom.md` keeps the part rationale and the lifecycle record; **this file is the purchasing list** and wins where the two differ. Figures are LCSC product-page snapshots read by research agents on 2026-12-27 (FIRST-HAND = the agent read the page or datasheet; SECOND-HAND = a search summary). They change daily: re-read stock and price before ordering. LCSC pages carry no lead time, so lead is UNVERIFIED everywhere. LCSC is not necessarily the brand's authorised distributor (not verified for any brand): for Si4732, ADE-1L+, AD8307/AD8310 and Si5351 buy a small lot first and bench-test it for fakes. JLCPCB library class showed "Extended" for every part read (SECOND-HAND). Taobao, 1688, AliExpress and Alibaba item pages could not be read.

## Decisions the owner must make

1. **Mixer.** The ADE-1L+ (LO +3 dBm) has 2 pieces at LCSC. The in-stock volume options are **Level-7** parts (ADE-1+ 172, HenryTech HT-ADE-2+ 108) that want about +7 dBm of LO, which a CMOS oscillator behind a pad may not deliver (arithmetic, unmeasured). Choose: buy 2 ADE-1L+ for prototypes and plan an LO buffer for a Level-7 mixer, or accept a different mixer and re-run the spur and gain budget in `receiver.md`.
2. **Display.** The Newhaven baseline is not sold in China. The 600+ cd/m2 panels found are made by Shenzhen firms with **no LCSC listing and no price or MOQ read**. Ask for quotes (see row 3).
3. **Cell.** No 18650 cell with a readable datasheet was found from a Chinese source. LCSC sells no cells. See row 8.
4. **Speaker, vent, BNC cap:** no verified China source with a datasheet IP rating.

## Purchasing list

| # | Function | Buy (LCSC number) | Stock | USD @1 / @10 | What changes versus `bom.md` |
|---|---|---|---|---|---|
| 1 | Mixer | Prototype: ADE-1L+ **C3176544** (stock **2**, 8.64 / 8.42). Volume: ADE-1+ C2942210 (172, 9.80 / 8.34, Level 7) or HenryTech HT-ADE-2+ C55072713 (108, 8.42 / 7.20, Level 7, datasheet unread) | 2 / 172 / 108 | | Level-7 parts need about 4 dB more LO drive; land pattern differs (HenryTech 8.3 x 6.9 mm). ADE-1LH+ has 0 stock |
| 2 | 100 MHz LO | MSTM **MST8011AI-12-33E100.000000** C51933763 (38 in stock, 0.80 / 0.65) | 38 | | Same 2520 footprint as the SIT8008, but **output-enable, not standby**, ±25 ppm (was ±20), datasheet 4.8 mA disabled; the 2 µA standby is lost, so power the LO from a switch or accept the idle current. Exact SIT8008 (C17622656) is pre-order only, 0 stock. 3225-footprint parts (SCTF C5179979 20k, YXC C4353707 4.5k) list 35-40 mA maximum and need a new footprint |
| 3 | Tuner | **SI4732-A10-GSR** C2155558 (2,564, 2.64 / 2.25) | 2,564 | | Same silicon as -GS (reel code). **No China substitute**, and the SI4735 backup has 0 stock in all LCSC variants (C1526089, C2155662, C17686189) |
| 4 | Log detector (paper fallback R3m only) | AD8310 C42711 (7,243, 10.24 / 9.13); Chinese Cosine COS8310 C56395427 (468, 8.41 / 7.27; 3 dB less range, 5.2 mA). AD8307 C495272 only 117 in stock, 17.62 / 16.88 | | | |
| 5 | LNA (optional) | **SPF5043Z** C470902 (5,205, 3.49 / 3.09) | 5,205 | | TSY-13LNB+ C3191221 has 10: drop it as a backup. PSA4-5043+ C5240848 (3,863) is a listed alternate, 3 V use unverified |
| 6 | LO synthesizer (R3m only) | Si5351A-B-GTR C504891 (19,943, 1.20 / 1.05); Chinese MS5351M C1509083 (1,870): register compatibility UNVERIFIED | | | |
| 7 | 21.4 MHz IF filter (R3m only) | HCI CF75M6-21.400-F15IL1.5AL C55129633 (23, 3.91 / 3.36) | 23 | | Pad assignment differs from the ECS part (signal pads 3 and 6) and 1.5 → 2.5 pF termination: footprint change. ECS parts are pre-order only (0 stock). No SMD 30 kHz option found |
| 8 | Buck-boost | **TPS63900DSKR** C1518762 (3,324, 1.00 / 0.87); backup TPS63802DLAR C2845237 (17,265, 0.97 / 0.82) | | | Cheaper than the DigiKey price. Richtek RT6150B is not pin-compatible |
| 9 | USB-C receptacle | Chinese 16-pin: G-Switch **GT-USB-7010ASV** C2988369 (213k, 0.084 @5+); Hroparts TYPE-C-31-M-12 C165948 (151k, 0.19 @5+) | | | GCT USB4105-GF-A is 0 stock at LCSC. **New footprint** (pad and tab drawings not read): redo the USB footprint before layout |
| 10 | USB ESD | ST **USBLC6-2SC6** C7519 (41,080, 0.168 @5+); Chinese clones UMW C2687116 (127k) etc. | | | Clones' capacitance and pinout unread: use ST's part unless a clone's datasheet is read |
| 11 | ESP32-C6 module | **ESP32-C6-MINI-1-N4** C5736265 (2,807, 4.01 / 3.51); backup WROOM-1-N4 C6034714 (301). The -H4 has 21 | | | Cheaper and better stocked than DigiKey. Espressif is a Chinese company |
| 12 | Class-D amp | PAM8302AASCR **C113367** (10,563, 0.39 / 0.31); Chinese NS4150B C189961 (224,885, 0.148 @5+) | | | NS4150B is **not drop-in**: pin 2 needs 1 µF to GND, external 30 kΩ input resistors, outputs swapped, 120 ms start-up |
| 13 | Display connector | XUNPU FPC-05F-xxPH20: 18-pin **C2856802** (26k), 28-pin C2856807 (420), 40-pin C2856812, 10-pin C2856798, ~$0.12-0.22 @5+ | | | Bottom-contact, flip-top. Whether the panel tail needs top or bottom contact is unresolved: order a few of each (top-contact: HanElectricity C22459557 18-pin) |

## Display (row 3 of the decisions)

Panels with a datasheet luminance of 600 cd/m2 or more, all with a 0.5 mm FFC (FIRST-HAND datasheets, no price or MOQ read, none on LCSC/JLCPCB):

| Panel | Size / IC | cd/m2 | Backlight | FFC | Range |
|---|---|---|---|---|---|
| **MAXEN MX-013NS18HFH-N02** | 1.3 in 240 x 240, ST7789V3 per the drawing (web page says ST7789V) | 1000, anti-glare | 60 mA | 18-pin | -20 to +70 C |
| HOTHMI TFT-H015A2QQIST7N10 | 1.54 in 240 x 240, ST7789 | 700 | 60 mA | 10-pin | -20 to +70 C |
| HOTHMI TFT-H013A6QQIGC7N10-V1 | 1.3 in **round**, GC9A01 | 750 | 40 mA | 10-pin | -20 to +70 C |
| HOTHMI TFT-H020A4QVIST6N40 | 2.0 in 240 x 320, ST7789V | 600 | 80 mA | 40-pin | -30 to +85 C |

Recommendation: ask MAXEN and HOTHMI for samples and a quote (price, MOQ and lead are all unknown). The MAXEN is the closest to the Newhaven baseline (1000 cd/m2, anti-glare, 1.3 in so it fits the prototype's 240 x 240 layout) and draws less backlight current (60 mA vs 100 mA, which lifts the runtime in `power-budget.md`). None of the datasheets gives a sunlight reflectance figure, so sun readability stays a bench test. LCSC's in-stock colour panels are 400 cd/m2 or less or breakouts with 2.54 mm headers (C5329586, C5329587, C2890618, C5329582).

## Speaker, vent, antenna connector (rows 4 to 6 of `bom.md`)

| Item | Best China option found | Gap |
|---|---|---|
| Speaker | XHXDZ 2840-8R2W-IP67 **C50387234** (28 x 40 mm, 8 Ω, F0 800 Hz, 12 in stock); Manorshi LDS40H11R8F21M (F0 300 Hz, MOQ 1,000, $0.28-0.30) | "IP67" is only in the XHXDZ part name; Manorshi only says "waterproof" in its title. The 300-1600 Hz low end is not covered by either with a datasheet IP rating. Same Sky CMS-405-158N-67 is not sold in China |
| Channel switch | CAX **MTS102B1** C55159888 (SPDT ON-ON, 1,068, 1.35 / 1.13, -25 to +85 C) | **No IP rating anywhere** and no sealed Chinese switch found. Knitter and E-Switch are not at LCSC. Seal it with a boot or accept a weaker IP target |
| Buttons | XYECONN TS018A-TBY1FH4.3 **C22385154** (12 x 12 SMD, 1,280, MOQ 5, 0.127; its drawing prints IP67 with no test standard); genuine Omron B3W-4055 C86917 (7,067, 0.45 / 0.36; datasheet says IEC IP67, terminals excluded) | The XYECONN is SMD, the old MEC part was through-hole |
| Vent plug | none verifiable (AliExpress M12 x 1.5 listings are marketing only) | No datasheet, maker or test report: bench test, or use a different pressure-equalising method |
| BNC bulkhead | HenryTech HL2-BNC-50KY **C22468765** (452, 1.30 / 1.10; 3/8-32 thread, nut and washers) | No IP rating and no O-ring: add a gasket |
| BNC dust cap | none verified | AliExpress item only, marketing |
| Yagi tube | 6063 aluminium tube from AliExpress (no seller or lengths verified) | |

## Battery (row 8)

| Item | Finding |
|---|---|
| Protected 18650 cell | **No China source verified.** LCSC sells no cells; no readable datasheet from EVE, Lishen, BAK, Great Power or Ampace; Nitecore's NL1834 page (3,400 mAh, 69.3 mm, 2 A, "IPX6") does not say whether it is protected or give cut-off voltage, temperature range or UN 38.3 status. The AliExpress "NCR18650B with PCB" (EUR 15.59) and "4,400 mAh" listings are counterfeit or overstated-capacity risks (no real 18650 holds more than about 3,600 mAh): do not accept them |
| Cell shipping | Lithium cells shipped from China need a UN 38.3 report and a state of charge of 30 % or less; air shipping may be refused |
| Holder | MYOUNG **BH-18650-A6AJ012** C19184084 (1,929, 1.35 / 1.12) | its drawing shows a "69 ±0.5" dimension; if that is the clear span, the 70.5 mm protected cell **will not fit**. Test one cell before ordering 15. Alternatives: BH-18650-B1BA002 C2988620 (SMT, 86 mm overall, clearance not dimensioned), BH-18650-A1AJ006 C5290175 (0.70 / 0.56, "70 ±3") |
| Pouch backup | AliExpress item only, no datasheet |

## Not researched

LM66100 and TPD4E05U06 (optional parts; LCSC search was blocked), the bandpass filter, the switched attenuator, the 21.5 MHz LC filter and the shield can.
