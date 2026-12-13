# Parts lifecycle audit

Trigger: the owner noted that the SN74CBT3253 listed for the R2 mixer is not recommended for new designs. The BOM was built from price and stock lookups and never
checked lifecycle status. This audit read the status of the parts the repo recommends from manufacturer or distributor product pages (analysts), then a verifier re-checked every
non-active or unconfirmed result. Status text is quoted from the pages as relayed by a page-reading tool, so treat statuses as snapshots dated 2026-12-13.

**Coverage:** 101 parts extracted from the docs, 24 of them rejected by the design; 77 checked (54 active, 6 obsolete, 17 unknown). **Not covered:** passives, connectors, generic lines, and several parts
the verifier could not confirm (below). This is a first audit, not a guarantee.

## Problems found
| Part | Role | Status | Action |
|---|---|---|---|
| **SN74CBT3253PWR** (TI) | R2 passive mixer | Family **NRND**; the PWR orderable is **Obsolete** ("no longer in production") | Replace with **SN74CB3Q3253PWR**: ACTIVE, VCC 2.3-3.6 V (runs from 3.3 V), 500 MHz bandwidth, pinout matches pin for pin (verifier read both pin tables). **Bench-prove at a 121 MHz LO**: Ron, charge injection and control thresholds differ. SN74CBT3253C is active but still 4-5.5 V, so it does not fix the 3.3 V problem. |
| **NXP SA615 / SA605 / SA612** | Reference-topology IF chips, R2 option A | **Discontinued** ("No Longer Manufactured") | Drop them as candidates. AKM AK2365A is listed active by DigiKey but as a 57.6 MHz RF detector, so it is not a verified drop-in; treat topology A as unsourceable until proven otherwise. |
| **NKK M2012SS1W01** | Channel-switch candidate | **Obsolete** (DigiKey) | Removed. Use C&K / Littelfuse **L102011SS03QE** (baseline, active) or 7101SYCQE (active per DigiKey detail page). |
| BAP64-xx (NXP PIN diodes) | Switched-attenuator option | DigiKey shows the NXP variants **Obsolete**; Nexperia page blocked | Do not use until a current part is chosen (MACOM MA4P7433-1141T is a candidate, **not verified** for this use). |
| Adafruit 1393 (Sharp 1.3 in LCD) | Power/daylight reference only | Discontinued; Adafruit 3502 replaces it | Reference only, not in the product BOM. |

## Supply risk found along the way (not a lifecycle status)
- **STM32U083KCU6**: Active, but DigiKey shows **stock 0 and a 52-week lead time**. For a batch of 10-15, check authorised distributors, or fall back to the STM32L412K8U6 (Active; low-power but not verified equivalent).
- TPS63900, TPS63802, TLV61220 and others: active, but TI direct stock showed 0 at fetch time. Check distributors.

## Baseline and fallback parts: status as read
Active (DigiKey or TI page): TPS63900DSK(R), TLV9062IDR, Si4732-A10-GSR, Si5351A-B-GTR, SPF5043Z, AD8310ARMZ-REEL7, STM32U083KCU6, LS013B7DH03, PAM8302AASCR, CMS0201KLX,
Keystone 2462RB, C&K L102011SS03QE, Kingbright WP59EGW and DC-10EWA, BNC 112404.
The verifier could **not** re-confirm AD8310 and AD8307 (the analyst read DigiKey "Active"; the Analog Devices page timed out), the RP2040/RP2350, ESP32 parts, nRF parts, W25Q128 and MAX98357. Also
LM386, TPS3839 and TPS61097A-33 were checked by the verifier and are Active.

## Unknown (no status field found)
10.7 MHz ceramic filters SFELF10M7 and LT10.7MA5 (maker not identified; both were already zero-stock), NCD0805R1 LED, LCSC clones of the TLV61220 (Tech Public, MSKSEMI), ME2108A33PG,
the unbranded AliExpress toggles, E-Switch EG1218, XKB SS-12D10L5, MSK12C02, RTL-SDR dongle, Waveshare e-paper module. A verifier could not confirm the "Active" status of Kingbright L-59EGW's replacement WP59EGW or of
1101M1S3ZQE3 from the pages it read.

## Rule going forward
Before a part goes into the baseline or the fallback, record its lifecycle status and source next to its price and stock. Re-run this audit before ordering the batch.
