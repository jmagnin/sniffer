# 03 - Components, enclosure, antenna, PCB and cost (121.5 MHz DF handheld)

Scope: candidate parts per block, independent of the final RF architecture (RF front-end / demodulator is covered elsewhere). Batch of 10-15 units.
Research date: 2026-12-13. All prices are snapshots, not quotes.

**Reassessment overlay (2026-12-13).** [`../reassessment.md`](../reassessment.md) is the authoritative final design. Where this file disagrees with it, the reassessment wins. Rows below are marked **FINAL**, **BACKUP**, **SUPERSEDED**, **DROPPED** or **OPEN** accordingly, and superseded content is kept for its sourced figures. Nothing here is bench-measured. Statuses, stock, lead times and USD prices tagged **[DK]** are DigiKey snapshots read on 2026-12-13; they are second-hand with respect to the manufacturer, because no manufacturer lifecycle page was read for any final-design part unless stated (Mini-Circuits 403, ST, SiTime, Skyworks and ADI timeouts or 404). The final-design parts are collected in sections 1 (MCU), 2 (display), 3 (audio), 4.1a/4.3 (power, cells), 5 (antenna connector, coax, enclosure), 9 (switches, buttons, vent) and 12 (R1 receiver chain). The full lifecycle audit is in [`../parts-lifecycle.md`](../parts-lifecycle.md).

Scope (user decisions, latest first): product must fit 100 x 100 mm (section 5); power is 2 x AA or AAA cells (reassessment: 2 x AA alkaline; AAA is unsupported: 2 x AAA alkaline gives 15.2-20.2 h with no LNA for LO 12-3 mA, per `tools/power_budget.py`, a model run, alkaline, room temperature, normal audio, not a measurement) with a regulated 3.3 V rail, chemistry not restricted so a buck-boost is the baseline (no 18650, charger, protection IC or USB-C), see section 4; VHF 121.5 MHz only (no 406 MHz/UHF parts); two selectable channels, 121.500 MHz (real) and 121.375 MHz (exercise/test), see section 9; China sourcing allowed alongside EU, see section 10. Where section 10 contradicts the PCB fee estimate in section 6, section 10 is the newer one.

## Method and legend

- **[V-LCSC]**: read from the LCSC product page (USD, price at the 10-piece break, stock at fetch time). URL pattern `https://www.lcsc.com/product-detail/<Cxxxx>.html`.
- **[V-OP]**: read from an Octopart aggregator listing (EUR, break nearest qty 10-15 for the named distributor). URL pattern `https://octopart.com/search?q=<MPN>`. The part exists (MPN returned by Octopart), but the figure is a third-party aggregate: re-check on the distributor's site before ordering.
- **[V-DS]**: figure read from the manufacturer datasheet fetched in this session.
- **[DK]**: part status, stock, manufacturer standard lead time and price read from the DigiKey (US, USD) product page by the lifecycle check on 2026-12-13 (full rows in `../parts-lifecycle.md`). The status is DigiKey's, not the manufacturer's. Stock at Mouser, Farnell, TME and LCSC is unknown unless stated.
- **unverified**: not confirmed from a source in this session (from memory or generic estimate). Do not budget on it without checking.
- Mouser/Farnell/DigiKey direct pages were not fetchable (JS or 403) in the original research, so older distributor prices come via Octopart. Stock numbers drift daily. For the final-design parts the [DK] USD figures replace the Octopart EUR figures, several of which (BNC 112575 EUR 2.154, Hammond 1554MPB1 EUR 17.907, 1557BAGY EUR 12.205, Knitter MTE 106 D EUR 6.628, E-Switch 200A EUR 3.577) could not be reproduced and are not used.
- Currency: EUR for Octopart rows, USD for LCSC/JLC/Waveshare/[DK] rows. No FX conversion applied; for a rough total treat 1 EUR ~ 1.1 USD (assumption).

## 1. MCU candidates

Receiver duty assumed: sample RSSI/ADC at ~10-100 Hz, drive display and audio. An internal 12-bit ADC and a few GPIO/PWM are enough; BLE/WiFi not required. Active-current rows are datasheet values at the stated conditions; "n/a in DS" means the datasheet text has no figure.

| MCU | Mfr | Orderable PN | Core / ADC | Sleep / active (datasheet) | Price | Source / stock note |
|---|---|---|---|---|---|---|
| RP2040 | Raspberry Pi | SC0914(13) (LCSC C2040) | 2x M0+ 133 MHz, 4-ch 12-bit ADC, no internal flash | DORMANT = "zero dynamic power" state [V-DS]; no mA/uA figures in datasheet text. Needs external QSPI flash | $1.01 @10 [V-LCSC C2040], stock 38,553; Mouser EUR 0.649 [V-OP] | [datasheet](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf). Cheapest; highest sleep floor of the list, plus flash chip (W25Q128JVSIQ $1.83 @10 [V-LCSC C97521]; smaller flash cheaper, unverified) |
| RP2350A | Raspberry Pi | SC1509-A4 | 2x M33 or RISC-V 150 MHz class, 12-bit ADC, no internal flash | Switching regulator + low-Iq LDO mode (up to 1 mA retention) and POWMAN low-power states [V-DS]; no uA figures in datasheet text | EUR 0.835 Mouser, 0.918 DigiKey (1 pc) [V-OP]; TME 0.97 @10 | [datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf). Needs external flash. Better sleep modes than RP2040; newer ecosystem |
| ESP32-C3-MINI-1-N4 (module) | Espressif | ESP32-C3-MINI-1-N4 (LCSC C2838502) | RISC-V 160 MHz, 12-bit SAR ADC, 4 MB flash in module, PCB antenna | Deep-sleep 5 uA, light-sleep 130 uA; CPU running at 80 MHz, modem-sleep, peripherals off: 17 mA [V-DS Tables 5-8/5-9] | $2.79 @10, stock 2,728 [V-LCSC] | [datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf). Pre-certified module = no flash/crystal layout. 2.4 GHz radio is an unwanted noise source next to a 121.5 MHz receiver, keep it off. Active current ~10x STM32U0 class |
| STM32U083KCU6 | STMicroelectronics | STM32U083KCU6 (UFQFPN32) | M0+ 56 MHz, 256 kB flash, 12-bit ADC | Run 52 uA/MHz; Stop 2 825 nA (RTC) / 695 nA; Standby 160 nA; Shutdown 16 nA [V-DS] | EUR 2.89 Mouser @10, Farnell 2.71 @10 [V-OP] | [datasheet](https://www.st.com/resource/en/datasheet/stm32u083kc.pdf). **SUPERSEDED: the U083 is not buyable** (reassessment; 0 stock, 52 weeks per the audit). Its datasheet figures stay as the sibling reference for the STM32U073KCU6 in the table below. Best low-power numbers verified here; internal flash, no extra chip |
| STM32L412K8U6 | STMicroelectronics | STM32L412K8U6 | M4F 80 MHz, 64 kB flash | not read in this session (unverified) | EUR 2.76 Mouser @10, Farnell 2.65 @10 [V-OP] | **NOT a fallback** (reassessment): DigiKey 0 stock, 52 wk; TME 0, special order, MOQ 490 (verifier's lifecycle check) |
| nRF52832 | Nordic | NRF52832-QFAA-R | M4F 64 MHz, 12-bit SAADC | Datasheet fetch blocked (403). Figures unverified | EUR 3.29 Farnell @10 [V-OP] | Bluetooth not needed; mostly a price/size alternative |
| nRF54L15 | Nordic | NRF54L15-QFAA-R | M33 128 MHz | Not verified (docs page returned nav only) | EUR 3.35 Farnell @10 [V-OP] | Newer, low power; ecosystem less mature |
| nRF52840 | Nordic | NRF52840-QIAA-R (LCSC C190794) | M4F 64 MHz, USB | unverified | $6.09 @10 [V-LCSC] | Overkill for this application |

Recommendation (component view only, original research): STM32U083KCU6 for battery life, RP2040/RP2350 for cheapest + easiest firmware (Pico SDK, UF2 drag-and-drop for 15 units), ESP32-C3 module only if its 2.4 GHz noise is acceptable (it can stay in deep sleep or radio-off). **Superseded by the final choice below: STM32U073KCU6 primary, STM32U031K8U6 backup, because the U083 is not buyable.**

### 1.1 Final MCU choice (reassessment; status, stock, lead time and USD price: [DK] 2026-12-13)

| Role | Part | Spec | Lifecycle status | Stock / lead time / price | Caveats |
|---|---|---|---|---|---|
| **FINAL (primary)** | STM32U073KCU6 | UFQFPN32 5x5, 256 KB flash, 40 KB SRAM, 12-bit DAC | DigiKey 'Active' (re-read by the reassessment). ST's own status UNREAD (ST page timed out), so manufacturer status is unconfirmed | DigiKey 5,956 in stock, 52 wk, $3.117 @10; TME 0. Mouser, Farnell, LCSC unread | Pin parity with the U083 is a track claim, not independently confirmed: verify against DS14548 and DS14463 before the PCB is released. Buy the whole batch plus spares (about 30) in one order: 52-week lead time means no second order. The core uses float and std::exp on a Cortex-M0+ with no FPU; run time at 8 MHz is unchecked |
| **BACKUP** | STM32U031K8U6 | same footprint, 64 KB flash / 12 KB SRAM | DigiKey 'Active' (lifecycle check); ST status unread | DigiKey 9,620 in stock ($2.047 @10), TME 278 ($1.87 @10+), 52 wk | No firmware sizing yet (flash/SRAM adequacy unverified) |
| Re-spin option | Renesas R7FA2L1AB2DFL#AA0 | LQFP48 | Renesas page 'Active', longevity until 2037 ([Renesas RA2L1](https://www.renesas.com/en/products/ra2l1)) | DigiKey 2,204, 18 wk, $2.881 @10 | Needs a PCB re-spin |
| Re-spin option | TI MSPM0L1306SRHBR | 4 KB SRAM, no DAC | TI page 'ACTIVE' | DigiKey 2,301, 26 wk, $1.423 @10 (TME figure not confirmed) | Needs a PCB re-spin; no DAC |
| Not usable | STM32U083KCU6 | | not buyable | see row above | |
| Not usable | STM32L412K8U6 | | DigiKey 0 stock | 52 wk | NOT a fallback |

The U083-derived datasheet figures quoted in sections 4.0, 4.2 and 4.2b (supply range, Shutdown/Stop currents, VREFINT_CAL address, ADC source impedance) were read from the U083 datasheet; re-check each on the U073 (and U031) datasheet before relying on it.

## 2. Display

| Option | Part | Key spec | Price | Notes |
|---|---|---|---|---|
| **FINAL**: memory LCD (reflective) | Sharp LS013B7DH03, 1.28" 128x128 | Reflective, no backlight, SPI-like interface. Spec LD-26X06A (dated 2014, read by the ui_mech track): supply 2.7-3.3 V (3.6 V abs max), VIH = VDD-0.1 V, SCLK 1.1 MHz, -20 to +70 C, no seal or adhesive on the panel. 12 uW typ / 50 uW at 1 Hz update per the reassessment (Sharp spec); keep 0.2 mA as margin for faster updates until measured. Sibling Sharp 1.3" 96x96 module: "12 uW (4 uA at 3.3 V)" at 1 Hz refresh, "daylight readable" ([Adafruit 1393](https://www.adafruit.com/product/1393), discontinued) | **[DK] 2026-12-13: $9.60 @10 (USD)**; 33,295 in stock; 28 wk; DigiKey 'Active' ([DigiKey](https://www.digikey.com/en/products/detail/sharp-microelectronics/LS013B7DH03/5300387)); sole source; Sharp's own page unread. The earlier DigiKey EUR 8.90 @10 / 7.40 @100 [V-OP] is superseded | Best sunlight + power combo. Needs VCOM toggle (1 Hz+) from MCU. The Sharp spec bans chloroprene and oxime-cure silicone near the polarizer (seal material, section 5). Bench: current at a live-bar update rate (spec gives 1 Hz only), cold behaviour at -20 C, sunlight readability, keep the 3.3 V rail at or under 3.3 V. Backup: none equal (LS013B7DH05 not stocked at DigiKey in small quantities) |
| **FINAL**: display FPC connector | Panasonic AYF531035 (series Y5B) | 10 pos, 0.5 mm pitch, right-angle SMD, contacts top and bottom, 1.00 mm height; the connector Sharp's spec recommends (per the ui_mech track) | **[DK] 2026-12-13: $0.745 @10 (USD)**; 14,875 in stock; 17 wk; DigiKey 'Active'; Panasonic's own page unread. The EUR 0.685 @10 quoted earlier was not reproduced | Pad side and tail thickness match of the Sharp FPC to this connector is NOT verified. Check before the PCB order |
| Larger memory LCD | Sharp LS027B7DH01A 2.7" 400x240 | Same family | DigiKey EUR 21.89 @10 [V-OP] | Too costly for this project |
| E-paper | Waveshare 1.54inch e-Paper Module, 200x200 | Full refresh 2 s, partial 0.3 s, refresh 26.4 mW typ, standby < 0.017 mW, 3.3/5 V ([product page](https://www.waveshare.com/1.54inch-e-paper-module.htm)) | $8.79 @10-49 (page) | Zero hold power, readable in sun, but 0.3 s partial refresh is too slow for a live signal-strength bar. Good only for a static bearing/log screen |
| LED bar-graph (**weak fallback only**, reassessment; lifecycle status not read) | Kingbright DC-10EWA (10-segment) | 10-segment high-efficiency red array, 5.08 mm | Mouser EUR 3.00 @10, Farnell 2.82 @10 [V-OP]; stock 212 / 169 | Cheapest and fastest-reacting for RSSI, sunlight-readable; draws up to ~10 mA per lit segment (datasheet not read; typical, unverified) so use PWM/low current |
| 7-segment (1 digit) | Kingbright SC56-11EWA | 0.56", red, common-anode/cathode per suffix (datasheet not read) | Farnell EUR 1.39 @10, Mouser 1.36 @10 [V-OP] | 3 digits = ~EUR 4. Fine for dB/bearing number |
| OLED 0.96" SSD1306 | generic module / Adafruit 938 | I2C/SPI, 128x64 | Adafruit 938 EUR 18.50 Mouser [V-OP]; no-name modules on marketplaces ~ a few EUR (unverified) | Low contrast in direct sunlight (general knowledge, unverified), 10-20 mA typical (unverified). Not recommended outdoors |

Pick (final design, reassessment): **Sharp LS013B7DH03 with Panasonic AYF531035**, as in `../architecture.md` and section 11 below. The original pick here (LED bar + audio tone, upgrade to the memory LCD if a numeric/bearing readout is wanted) is **SUPERSEDED**: the LED bar is kept only as a weak fallback, and the LS013B7DH03 is the sole-source display (stock above). Cold limit: display -20 C; if SATER winter use goes below -20 C the display must change (owner decision 3).

## 3. Audio out

| Item | Part | Key spec | Price | Notes |
|---|---|---|---|---|
| Class-D amp | PAM8302AASCR, Diodes Inc., MSOP-8 (LCSC C113367) | 2.5 W @ 4 ohm / 5 V; 2.0-5.5 V (so it runs from the 3.3 V rail); Iq 4 mA typ no load; shutdown < 1 uA [V-DS]; fixed 23.5 dB gain | $0.31 @10, stock 15,940 [V-LCSC]. **FINAL. [DK] 2026-12-13: DigiKey 'Active', 60,182 in stock, 28 wk** (DigiKey price not recorded by the reassessment); Diodes' own page unread | [datasheet](https://www.diodes.com/assets/Datasheets/PAM8302A.pdf). Drive the SHDN pin from the MCU to avoid the 4 mA idle drain; sustained output must be firmware-limited, see section 4.1c |
| Class-D amp (alt.) | TPA2005D1DGNR, TI | MSOP-8 PowerPAD, 8 ohm | Mouser EUR 0.79 @10 [V-OP] | Adjustable gain |
| I2S amp (alt.) | MAX98357AETE+T, ADI | 3.2 W mono, digital I2S input | Mouser EUR 1.90 @10 [V-OP] | Only if audio is synthesised digitally; analog AM demod output suits PAM8302A better |
| Speaker 20x20 mm (**DROPPED**) | Same Sky CMS0201KLX | 2 W, 8 ohm | Mouser EUR 5.57 @10, 3.83 @100 [V-OP]; stock 173 (old). **[DK] 2026-12-13: 0 in stock, 1,000 expected 19-Apr-2027** | Replaced by the speaker candidates below |
| **OPEN**: speaker, IP67 candidate | Same Sky CMS-405-158N-67 | 40 mm round, 5.60 mm seated height, 8 ohm, IP67 (DigiKey listing), 680 Hz-20 kHz, self-resonance 850 Hz, rated 1.5 W (max 2 W), SPL 103 dB at 1.5 W / 100 mm, -20 to +60 C (all as listed on DigiKey) | **[DK] 2026-12-13: $3.452 @10 (USD)**; 553 in stock; 18 wk; DigiKey 'Active'; Same Sky page unread | IP67 is the component rating, not the printed case. Saves roughly 6 mm of stack height (reassessment). Default to this part only if the bench listen test passes (below) |
| BACKUP speaker | Same Sky CMS-3060-128SP-67 | 30 mm, IP67, 8 ohm, 680 Hz-10 kHz (these figures were NOT confirmed by the lifecycle check) | **[DK] 2026-12-13**: 703 in stock; 17 wk; $2.907 @10 (USD); DigiKey 'Active' | Fit in the 100 x 100 mm case not checked |
| **OPEN**: speaker, low-frequency candidate | PUI Audio AS04008PS-4W-WR-R | 4 W, 8 ohm, oval, 380 Hz resonance (low), solder lug ('Water Resistant', no IP number; the 380 Hz-20 kHz range and the water claim are carried from the proposal, not confirmed by the lifecycle check) | Arrow EUR 3.89 @10 [V-OP]; stock 150 (older reading, not re-verified). **[DK] 2026-12-13: $5.753 @10 (USD)**; 3,432 in stock; 28 wk; DigiKey 'Active' | Larger. Candidate if the IP67 speaker fails the low-frequency listen test |
| Magnetic buzzer (SMT) | Same Sky CMT-1603-SMT-TR | Electromagnetic, SMT | Mouser EUR 1.86 @10, Farnell 1.25 @100 [V-OP] | Beep only; no amp needed. Not suited for demodulated AM audio |
| Audio indicator (TH) | PUI AI-1223-TWT-5V-R | 85 dB, 2.0-2.6 kHz, 30 mA | RS EUR 2.56 @10 [V-OP] | Beep only |

**Speaker decision (OPEN, owner decision 8).** IP67 speakers respond from 680 Hz (resonance 850 Hz) while the ELT sweep runs 300-1600 Hz (secondary source, research/04, Wikipedia) and the firmware tone mapping 300-2000 Hz, so low-frequency response conflicts with waterproofing. Bench: listen to a 300-1600 Hz sweep through each speaker in the real cavity at 5-50 mW, and spray-test the assembled case (not the component). The 5 mW and 20 mW SPL estimates at 10 cm are the power track's arithmetic. Confidence low-medium. Cold limit: the IP67 part is rated -20 to +60 C.

Headphone jack: **removed from the BOM**. No sealed 3.5 mm jack could be verified: the only panel-mount stereo jack found, Switchcraft 35FM3S (EUR 7.2-9.5 @10-100 [V-OP], stock 0 at the listed distributors), has no sealing rating in its listing; the Same Sky SJ1-3523N (EUR 0.72 @10) is unsealed. Keep the jack only if a sealed part is confirmed later (open item). If audio loudness in noisy surroundings is a problem, use a more sensitive or larger speaker (for example PUI AS04008PS-4W-WR-R, 8 ohm, 4 W) with the sustained level limit from section 4.1c (sensitivity not read: unverified), rather than a headphone port. A sealed speaker opening (membrane/mesh) is not verified.

## 4. Power: 2 x AA or AAA cells, regulated 3.3 V rail (owner decision; final design: 2 x AA alkaline, AAA unsupported)

No 18650, no charger, no protection IC, no USB-C charge port. Supply is two primary or NiMH cells in series. The owner said "AA or AAA" and did not restrict the chemistry, so the regulator, loads and sense divider are qualified against the maximum voltage of every chemistry users may insert (4.0), and the baseline is a buck-boost.

Cell sizes (Bulgin catalog, EN 60086): AA = O14.5 x 50.5 mm, AAA = O10.5 x 44.5 mm ([Bulgin battery holder catalog](https://www.bulgin.com/products/pub/media/bulgin/data/Battery_holders.pdf)).

### 4.0 Chemistry vs rail: what pack voltage must the design survive?

Per-cell fresh-cell figures are not from manufacturer datasheets (Energizer's L91 datasheet URL returned 404); treat them as design assumptions to be checked. Wikipedia says only that devices designed for AA cells "will usually only take 1.2-1.5 V, unless specified by the manufacturer", and lists lithium iron disulfide as one of the common AA chemistries ([AA battery](https://en.wikipedia.org/wiki/AA_battery)).

| Chemistry | Fresh cell, light load (assumption) | Pack of 2 (max) | Boost-only converter (output stays regulated only if VIN < VOUT) | Buck-boost |
|---|---|---|---|---|
| Alkaline | about 1.5-1.6 V (unverified) | about 3.0-3.2 V | works, but little margin below 3.3 V | works |
| NiMH | about 1.4 V charged (unverified) | about 2.8 V | works | works |
| Lithium iron disulfide (Li-FeS2) | about 1.8 V per the team review; manufacturer figure **not obtained** | about 3.6 V | **fails**: VIN > VOUT, no regulation (the TLV61220 datasheet specifies line/load regulation only for VIN < VOUT [V-DS]; TPS61097A connects the input to the output through its bypass switch when disabled [V-DS]); the 3.3 V rail would follow the pack at about 3.6 V | works (input range 1.8-5.5 V) |

Load limits against that 3.6 V case: STM32U083 (sibling of the final STM32U073KCU6, whose own supply range was not read here) supply range 1.71-3.6 V [V-DS], RP2040 IOVDD absolute maximum 3.63 V [V-DS]: both sit at their limit. Sharp memory LCD: the Adafruit page for the sibling module says it runs on 3 V and 3 V logic ([Adafruit 1393](https://www.adafruit.com/product/1393)); the LS013B7DH03 spec LD-26X06A gives a supply of 2.7-3.3 V with 3.6 V absolute maximum (ui_mech track's read; not re-read), so the display sits at its limit on a 3.6 V pack. So an unregulated 3.6 V rail is not acceptable. Reassessment: baseline stays 2 x AA alkaline; lithium is not needed, and 3 x lithium would sit at 5.37-5.49 V against the TPS63900 5.5 V recommended maximum.

**Decision needed from the owner**, with a recommendation:
1. **Recommended: buck-boost** (4.1), supports alkaline, NiMH and lithium, 1.8-5.5 V in. Cost about EUR 1-2 more than a boost-only part (estimate, unverified).
2. **Alternative: restrict to alkaline and NiMH** and use a boost-only part (4.1b, cheaper). Then the product needs a visible "alkaline or NiMH only, no lithium" label on the battery door and in the manual; a user inserting lithium AAs could push the rail to about 3.6 V (damage risk, unverified). I do not recommend relying on a label alone.

### 4.1 Buck-boost converters (baseline, all chemistries)

All figures [V-DS] from the TI datasheets fetched in this session. Prices and LCSC availability were **unverified** in the original research: the Octopart lookups for these parts were blocked (HTTP 403), and no LCSC codes were found. The reassessment since read DigiKey (US, USD) for the parts in section 4.1a; LCSC availability is still unread. Check TI/authorised distributors and the LCSC product page before ordering.

| Part | Input / output | Quiescent | Current capability | Notes |
|---|---|---|---|---|
| TPS63900DSK (WSON-10, 2.5 x 2.5 mm), [datasheet](https://www.ti.com/lit/ds/symlink/tps63900.pdf) | 1.8-5.5 V in, 1.8-5 V out programmable with external resistors, single-mode buck-boost (no mode transitions, low ripple) | 75 nA typ, 60 nA shutdown | > 400 mA for VI >= 2.0 V at VO = 3.3 V (typ 1.45 A peak switch limit); programmable input current limit 1 mA-100 mA or unlimited | Preferred. UVLO rising 1.73-1.77 V with 0.09-0.11 V hysteresis, so it stops at about 1.65 V (about 0.82 V per cell, alkaline end of life). Typical application: 2.2 uH inductor, 10 uF input, 22 uF output capacitor. **Set the input current limit to unlimited or at least 200 mA** (a 100 mA limit at 1.8 V in would cap the output near 40-45 mA, calculated at an assumed 80 % efficiency). Efficiency at 10-30 mA not tabulated in the text, curves not read: unverified |
| TPS63802 (DFN-10), [datasheet](https://www.ti.com/lit/ds/symlink/tps63802.pdf) | 1.3-5.5 V in (VIN > 1.8 V needed for start-up), 1.8-5.2 V out | 11 uA operating | 2 A for VI >= 2.3 V at VO = 3.3 V | **True shutdown with load disconnect**: fixes the pass-through problem of 4.2, so EN can be a real cutoff. 11 uA is about 150x TPS63900's Iq, acceptable against a 10-30 mA load |
| TPS63031 / TPS63030, [datasheet](https://www.ti.com/lit/ds/symlink/tps63031.pdf) | 1.8-5.5 V in, fixed or adjustable out, 1.2-5.5 V | below 50 uA | up to 500 mA boost mode (VIN > 2.4 V), 800 mA buck mode | Older and higher Iq; fallback |

#### 4.1a Final converter and rail parts (reassessment; status, stock, lead time and USD price: [DK] 2026-12-13)

| Role | Part | Lifecycle status | Stock / lead time / price | Notes |
|---|---|---|---|---|
| **FINAL** | TPS63900DSKR buck-boost (input current limit set to unlimited) | ti.com 'ACTIVE' ([TI](https://www.ti.com/product/TPS63900)) + DigiKey 'Active' | DigiKey 2,769 in stock, 26 wk, $2.463 @10 | Whether the output disconnects when EN is low is not stated in the datasheet text read (bench: output state with EN low and the load connected). Efficiency about 87-94% per the power track's reading of the datasheet figure (the repo uses 85%, conservative). Bench: UVLO hiccup on a tired pack at 0 C and -20 C (restart near 1.75 V), burst-mode ripple and harmonics near 21.5, 100 and 121.5 MHz, real efficiency at 30-80 mA |
| Optional | TPS22917DBVR load switch for the LNA / Si4732 rail | ti.com 'ACTIVE' + DigiKey 'Active' | DigiKey 111,982, 26 wk, $0.407 @10 | Only if the TPS63900 shutdown-state test shows it is needed. Enable polarity not verified (TI page also lists a -L variant). Not needed for the 100 MHz oscillator (section 12) |
| **BACKUP** | TPS63802DLAR | ti.com 'ACTIVE' + DigiKey 'Active' | DigiKey 12,355, 26 wk, $2.549 @10 | Documented load disconnect per the power track's datasheet read, which the lifecycle check did not re-verify |
| Backup, datasheet unread | RT6150BGQW | DigiKey 'Active' only | DigiKey 4,303, 13 wk, $1.445 @10 | Use only after its datasheet is read (Iq, load disconnect, pinout unread) |
| Not available | TPS62840DLCR, TPS63060DSCR | TPS62840DLCR DigiKey 'Active'; TPS63060DSCR status not recorded here | Both at 0 DigiKey stock (reassessment); TPS62840DLCR: 1,917 expected 04-Jan-2027, 1,083 on 20-Jan-2027 | Only matter for 3 cells with lithium |
| Not recommended | TPS63031 / TPS63030 | not lifecycle-checked | not read | Older, higher Iq |

Other distributors, TI's own stock and LCSC/JLC availability are unread for all of these.
### 4.1b Boost-only converters (only if chemistry is restricted to alkaline/NiMH)

Datasheet figures [V-DS]; "graph" values are my approximate readings of datasheet curves. These do not regulate when VIN > VOUT (see 4.0).

| Part | Iq | Efficiency at about 10 mA | Input / output | Price | Notes |
|---|---|---|---|---|---|
| ME2108A33PG (Microne, SOT-89-3, fixed 3.3 V, PFM, non-synchronous), LCSC **C236803**, stock 2,565, JLC Extended | 9 uA typ (IDD2); 50 uA w/o external parts | 85 % typ at 10 mA, VIN = 0.6 x VOUT | 0.9-6.5 V operating, start-up <= 0.9 V | $0.095 @5, $0.074 @50 [V-LCSC] | Cheapest verified, in LCSC stock. Needs an external Schottky (1N5817/5819 class; SS34 C8678 is JLC Basic), 33 uH (DCR < 0.5 ohm) and a 100 uF tantalum cap per its datasheet; PFM ripple up to 180 kHz with a possible harmonic near 121.5 MHz: keep away from the RF section and filter the rail |
| TLV61220DBVR (TI, SOT-23-6, adjustable 1.8-5.5 V, synchronous), [datasheet](https://www.ti.com/lit/ds/symlink/tlv61220.pdf) | 5.5 uA typ; 0.2 uA shutdown | graph: about 85 % at 1.7 V in, about 93 % at 3.2 V in | 0.7-5.5 V in, start 0.7 V, UVLO 0.5-0.7 V; about 0.1 A max output at 1.7 V in (graph) | EUR 0.39 @1 (Octopart, earlier lookup) [V-OP] | LCSC only lists clones: Tech Public TLV61220DBVR-TP **C47117507** ($0.24 @5, stock 3,650), MSKSEMI MSTLV61220DBVR **C49208391** ($0.28 @5, stock 2,875), both JLC Extended; not TI silicon, specs unverified |
| TPS61221DCKR (TI, SC-70-6, fixed 3.3 V) | 5 uA typ (VOUT pin), 7.5 uA max | same family curves | 0.7-5.5 V in | EUR 0.60 @1 [V-OP]; [datasheet](https://www.ti.com/lit/ds/symlink/tps61221.pdf) | No LCSC code found |
| TPS61097A-33DBVR (TI, SOT-23-5, fixed 3.3 V) | under 5 uA typ; 5 nA shutdown | graph: roughly 80-90 % at 10 mA over 1.2-3 V in | 0.9-5.5 V in, UVLO 0.6-0.8 V | EUR 1.20 @1 [V-OP]; [datasheet](https://www.ti.com/lit/ds/symlink/tps61097a-33.pdf) | Bypass switch connects battery to load in shutdown |
| LTC3525ESC6-3.3#PBF (ADI), LCSC C107856 | not read | not read | | $4.15 @1; stock 0 [V-LCSC] | Out of stock; not recommended |

### 4.1c Sustained audio current and converter sizing

A continuous search tone is a sustained load, not a transient, so the amp output must be limited in firmware and the converter sized for it at minimum pack voltage; the capacitor only covers transients.

Estimate (my arithmetic; amp efficiency 80 % is an assumption, the PAM8302A efficiency curve was not read; speaker loudness at these powers is unverified): amp supply current at 3.3 V = P_out / (0.8 x 3.3 V) + 4 mA (PAM8302A quiescent, [V-DS]). Rest of the system assumed 30 mA at 3.3 V.

| Sustained audio into 8 ohm | Vrms | Amp current at 3.3 V | Total 3.3 V load | Pack current at 1.8 V in (80 % converter efficiency, assumption) |
|---|---|---|---|---|
| 25 mW | 0.45 V | 13.5 mA | 43.5 mA | about 100 mA |
| 50 mW | 0.63 V | 23 mA | 53 mA | about 120 mA |
| 100 mW | 0.89 V | 42 mA | 72 mA | about 165 mA |

Rules:
- Firmware caps the **sustained** (continuous) tone at 50 mW rms into the speaker (about 0.63 V rms into 8 ohm) by limiting PWM/DAC amplitude; peaks above that only for short beeps. Confirm audibility by measurement with the chosen speaker; if more loudness is needed, use a more sensitive speaker rather than more power.
- Boost-only converters: TLV61220 can deliver about 0.1 A at 1.7 V in (graph, Fig. 2): the 53 mA total at 50 mW is about half of that; 100 mW (72 mA) is close to the limit. Buck-boost TPS63900: more than 400 mA for VI >= 2.0 V [V-DS], ample, but 1.8-2.0 V is not specified in that figure.
- Pack side: 120 mA continuous from two alkaline AAs is acceptable for the cell (capacity at that rate unverified); runtime will be dominated by the audio, so the squelch/mute logic matters.
- Capacitors: size them for **transients only**: C >= dI x dt / dV. Example: 100 mA step for 100 us with 50 mV droop gives 200 uF (my calculation); use a 22 uF output capacitor per the TPS63900 typical application plus about 100 uF local to the amp (value unverified, tune on the bench). A bigger capacitor does not fix a sustained overload.
- Shut the amp down (SHDN pin, < 1 uA [V-DS]) whenever the tone is not playing.

### 4.2 Low-voltage cutoff and battery-level sensing

Topology (decided): **the MCU, display, amp and RF chain all run from the regulated 3.3 V rail.** The split-rail option (MCU directly on the cells) is dropped, see 4.2b.

The ADC reference (VDDA) is the regulated 3.3 V rail, but the rail is **not guaranteed constant**: if the converter drops out (tired pack, UVLO) the rail follows the pack. The divider is ratiometric to VDDA, so **always compute VDDA from VREFINT** (VDDA = 3.0 V x VREFINT_CAL / VREFINT_DATA) and convert the reading with that value, never with a fixed 3.3 V. VREFINT is a fixed internal reference, so this stays correct when the rail sags. The divider must also be sized for the highest pack voltage, not the nominal one:
- **Final divider (reassessment, PROVISIONAL): 2 x 470 kOhm with a 100 nF capacitor at the ADC pin, permanently connected, no switch.** Ratio 1:2: a 3.6-3.7 V pack gives 1.8-1.85 V at the pin (below the 3.3 V reference); 1.9 V gives 0.95 V, which is 29 % of full scale, fine for 12-bit sensing (about 1.6 mV per LSB at the pack, calculated). Drain about 2-6 uA over a 1.9-5.4 V pack (my arithmetic: V / 940 kOhm), ten times lower than the 47 kOhm option, which matters after months in a drawer. A switched divider would need a pack-rated high-side switch (a ground-leg switch lets the ADC node float up to the full pack voltage), so none is used.
  - **Open risk:** the source impedance is about 235 kOhm, about 4.7 times the STM32U083 ADC limit of 50 kOhm at the slowest sample time (the ADC characteristics table titled "Maximum RAIN" in DS14463, read by the reviewer; cite by title, because table numbers differ between datasheets; the figure is not re-checked for the U073 or U031). The 100 nF capacitor acting as a charge reservoir should make it work, but that is an inference. ADC input leakage across 470 kOhm is not budgeted: for example 50 nA x 470 kOhm = 23 mV, about 2 % of a 1.2 V node (reassessment's example). Bench: divider accuracy across the pack range. Unverified.
  - **Fallback: 2 x 47 kOhm** (source impedance about 23.5 kOhm, datasheet-safe) with the same 100 nF, also permanently connected: the drain is 19-57 uA over 1.8-5.4 V (about 0.2 % of a 30 mA load at 5.4 V, about 5 years to empty a 2500 mAh cell with the device off, my arithmetic), and the time constant is 2.35 ms.
  - **Rejected: 2 x 1 MOhm** (500 kOhm source impedance, far above the 50 kOhm limit, from the 3-cell review).
- Thresholds are chemistry-specific. Alkaline starting points: warn at 2.2 V pack, shut down at 1.9 V (below that the TPS63900 UVLO at about 1.65 V ends operation anyway). NiMH: its curve is flat near 1.2 V per cell so the pack voltage is a poor gauge (warn near 2.2 V, unverified). Li-FeS2: flat discharge then collapse, thresholds not verified. If the owner restricts the chemistry, the table becomes one row.
- A voltage supervisor is optional: TI TPS3839 (150 nA, 0.9-6.5 V operating, thresholds 1.52, 1.67 (G18), 2.325 (G25), 2.63 V among others [V-DS], [datasheet](https://www.ti.com/lit/ds/symlink/tps3839.pdf); TPS3839G18DBZR about EUR 0.35 @1 from an earlier Octopart lookup). Use it to hold the MCU in reset below its threshold. Lifecycle, stock, lead time and price of the TPS3839 were not recorded (no row for it in `../parts-lifecycle.md`): UNVERIFIED. The reassessment says it can be dropped (power-track item, `../reassessment.md`), so it stays optional and is not in the final design.
- **Disabling the converter and the pass-through**: with TLV61220 and TPS6122x (pass-through in shutdown) and TPS61097A (bypass switch) the load stays connected to the cells when EN is low, so EN cannot be the cutoff by itself. TPS63802 has true load disconnect [V-DS]; TPS63900 has 60 nA shutdown current (output behaviour in shutdown not read: unverified; the reassessment found no load-disconnect statement and lists the EN-low output state as a bench test; the optional TPS22917DBVR load switch in 4.1a covers the LNA / Si4732 rail if needed). In every case the firmware also puts the MCU in its deepest mode (STM32U083 sibling figures, Shutdown 16 nA / Stop 2 825 nA [V-DS]; not read for the U073) and turns off the amp.

### 4.2b Split-rail option (MCU directly on the cells): dropped

Rejected after review, with reasons:
- At 1.8 V pack the MCU drives about 1.8 V high; a peripheral on the 3.3 V rail that needs VIH = 0.7 x VDD (2.31 V) will not see a valid high from MCU outputs, and 3.3 V peripheral outputs into an MCU at 1.8 V need tolerant pins. The display (3 V logic per Adafruit's sibling-module page), the radio parts and control interfaces would all need level translation or per-interface qualification across 1.8-3.7 V; I did not verify any of them.
- It also exposes the ADC reference (VDDA) to the pack: a fixed divider then reads a constant fraction of full scale, so thresholds never trigger. If this topology is ever revived, the supply must be measured with VREFINT: VDDA = 3.0 V x VREFINT_CAL / VREFINT_DATA, where VREFINT_CAL is the factory value stored at 0x1FFF 6EA4-6EA5, measured at VDDA = 3.0 V (+/- 10 mV), 30 C [V-DS]; VREFINT typ 1.212 V (1.182-1.232 V) [V-DS], conversion needs the VREFINT buffer enabled (12.5 uA typ while converting [V-DS]).

### 4.3 Battery compartment (sealed or not) and the 100 x 100 mm limit

Owner size limit: 100 x 100 mm (footprint; thickness limit not stated, assumed free).

| Variant | Part | Spec | Price | Notes |
|---|---|---|---|---|
| AA x 2, **sealed panel holder** | Bulgin BXS012/1 (bayonet cap, flange) and BXS012/2 (screw cap, front-panel mount) | AA, 2 cells, **front of panel sealed to IP67** (EN 60529), solder tabs, -30 to +70 C ([Bulgin catalog](https://www.bulgin.com/products/pub/media/bulgin/data/Battery_holders.pdf)); depth A = 120.4 mm (/1), 108.5 mm (/2) | TME EUR 15.20 @10 (BXS012/1, stock 112) [V-OP]; BXS012/2 stock 0 at the listed distributors | **Does not fit the 100 x 100 mm limit** (108.5 and 120.4 mm in line): only for reference |
| AA x 2, unsealed panel holder | Bulgin BX0012/1 | panel mount, solder tabs; depth 118.6 mm (catalog) | TME EUR 9.87 @10 [V-OP] | Also exceeds 100 mm |
| AA x 2, PCB holder (**FINAL**) | Keystone 2462RB | 2 AA cells, through-hole; 59.5 x 32.9 x 16.0 mm per Keystone catalog p.32 as quoted in `../three-cell-evaluation.md` (not on the DigiKey page), i.e. the cells sit side by side | TME EUR 1.47 @1-10, 1.17 @100; Mouser EUR 1.47 @10 [V-OP] (older). **[DK] 2026-12-13: DigiKey 'Active', 502 in stock (thin for batch plus spares), 14 wk** ([DigiKey](https://www.digikey.fr/fr/products/result?keywords=2462RB)); price in USD not recorded; Keystone page unread | Two AA cells in line would be 101 mm long (2 x 50.5 mm); the catalog footprint above is what makes it fit. Hydrogen vent for the alkaline compartment needed, no vent part validated (section 9 vent row) |
| AA x 3, PCB holder (**BACKUP**) | Keystone 2464 | 3 AA cells; 58.0 x 48.3 x 17.0 mm (catalog p.32 per `../three-cell-evaluation.md`; not on the DigiKey page) | **[DK] 2026-12-13: $1.517 @10 (USD)**; DigiKey 'Active', 14,050 in stock plus 8,400 at the factory, 11 wk | Only if the LNA is populated or the owner wants margin (3 x AA alkaline: 33.6-39.4 h with an SPF5043Z at 3 V for LO 12-3 mA, `tools/power_budget.py`, room temperature, normal audio; model, not measured). Cell-count decision is the owner's (decision 1) |
| Cell (optional) | Energizer L91 (lithium AA) | DigiKey 'Active'; the -BP-x multi-pack codes (L91BP-4, L91BP-8) are obsolete and L91BP-2 is discontinued at DigiKey; L91SBP-4 is Active | **[DK] 2026-12-13**: L91 115,940 in stock; bulk $3.06966 each at 620; L91SBP-4 332 in stock at $26.43 | Only on 2 cells. Capacity and voltage curve UNREAD; 3 x lithium sits at 5.37-5.49 V against the TPS63900 5.5 V recommended maximum |
| AAA x 2, PCB holder (**NOT SUPPORTED**: 2 x AAA alkaline gives 15.2-20.2 h with no LNA for LO 12-3 mA, `tools/power_budget.py`, model) | Keystone 2468RB | 2 AAA cells, through-hole | TME EUR 1.61 @1-10, 1.22 @100; Mouser EUR 1.55 @10 [V-OP] | Cells in line total 89 mm (2 x 44.5 mm), fits 100 mm only with very thin walls; side by side is the realistic layout. Bulgin lists no sealed AAA holder |
| Sealed door, DIY | 3D-printed lid with O-ring or printed TPU gasket (JLC3DP from $1.00 per part, [jlc3dp.com]) | | O-ring/gasket cost not verified (EUR 1-3 estimate) | Seal rating cannot be claimed without a spray/immersion test of a sample |

Baseline for a 100 x 100 mm case (final, reassessment): **two AA alkaline cells in a Keystone 2462RB with a gasketed 3D-printed door** (NBR or EPDM O-ring, section 5). Two AAA is not supported (15.2-20.2 h with no LNA for LO 12-3 mA, `tools/power_budget.py`: model, not a measurement). Modelled runtime on 2 x AA alkaline, room temperature, normal audio (20 mW), 85 % converter efficiency and 85 % capacity derate (assumptions): 37.9-50.5 h with no LNA and 22.4-26.3 h with an SPF5043Z at 3 V, for LO 12-3 mA (`tools/power_budget.py`; not measured). 24 h is a proposal in research/04, not an owner requirement. A Hammond variant with a battery compartment was not verified.

## 5. Antenna and mechanics

121.5 MHz: lambda = 2.467 m (calculated from c/f).

### Candidate antennas

| Option | Size at 121.5 MHz (calculated) | Cost | Where | Notes |
|---|---|---|---|---|
| 3-element Yagi, DIY | starting values from the sniffer manual's 3-element 121 MHz design [MAN p.17], as used in `../architecture.md` and `02-signal-and-rf.md` section 6: elements 1237 / 1178 / 1118 mm (reflector / driven / director, tip to tip, 10 mm aluminium tube), spacing 373 mm, boom about 0.75 m. **Starting values, must be tuned** (NEC simulation or SWR / RSSI-peak measurement). The earlier textbook-ratio values (1.22 / 1.17 / 1.09 m, spacing 0.49 m, boom ~1.0 m) are superseded | ~EUR 15-35 of aluminium tube/steel tape, PVC boom, BNC (unverified estimate) | Hardware store + BNC connector (Amphenol 112404 is DROPPED, see the connector table below) | Directive, cardioid with ~180 deg null. Wikipedia on ARDF: 2-3 element Yagis from flexible steel tape for 2 m work ([source](https://en.wikipedia.org/wiki/Amateur_radio_direction_finding)) |
| Tape-measure Yagi (folding) | Same layout, elements are steel tape-measure blades that flex and retract; the manual dimensions are for 10 mm aluminium tube, so the blades must be re-tuned (`02-signal-and-rf.md` section 6) | Steel tape ~EUR 5-15 each x3 (unverified) | Hardware store | Most portable; cut each blade to the re-tuned dimension, clamp to boom with 3D-printed holders. Expect gain ~6-7 dBd for 3 elements (general, unverified) |
| 2-element Yagi / 2-element quad | boom ~0.5 m | cheaper | DIY | Wider beam, easier for RSSI sweep; less gain |
| Small loop | diameter ~0.3-0.5 m | ~EUR 5 | DIY | Bidirectional with deep nulls (Wikipedia ARDF page describes loops for 80 m, same principle); needs sense antenna for ambiguity. Small loops at 121.5 MHz are inefficient but signal is strong when close |
| Doppler array (4 whips) | 0.586 m quarter-wave whips (calculated, 5 % shortening) on ~0.5 m baseline | 4 whips + switch ICs | DIY | No commercial 121.5 MHz Doppler board verified |
| Commercial Yagi | none verified | | | No commercial 121.5 MHz handheld Yagi was verified. Arrow Antennas site returned 403, WIMO 403, Passion-Radio returned no airband result. The Elk log-periodics found cover 2 m and above only, so they are not usable here |

Connector and feed (reassessment; status, stock, lead time and USD price: [DK] 2026-12-13; no manufacturer page was read for any of them):

| Role | Part | Lifecycle status | Stock / lead time / price | Notes |
|---|---|---|---|---|
| **FINAL** | Amphenol RF 112575 BNC panel jack (bulkhead, rear-side nut) | DigiKey 'Active' (ACX1836-ND, [DigiKey](https://www.digikey.com/en/products/detail/amphenol-rf/112575/2627850)) | 3,268 in stock, 12 wk, **$2.344 @10 (USD)** (the EUR 2.154 quoted earlier was not reproduced) | DigiKey lists no IP rating or sealing: watertightness at the connector is UNVERIFIED. No IP-rated BNC was found. Needs a gasket or O-ring at the case wall (no MPN) and a cap |
| **FINAL (candidate)** | Pomona 3839 BNC jack dust cap (brass, silver) | DigiKey 'Active', not a marketplace listing ([DigiKey](https://www.digikey.com/en/products/detail/pomona-electronics/3839/736704)) | 246 in stock, 2 wk, $6.17 @1 (bulk) | Finish and IP rating not listed: check before use. Pomona's own site unread. The cap is a 2 wk, 246-piece item: buy with the batch |
| **BACKUP** | Amphenol RF 112424 BNC panel jack (solder cup, bulkhead) | DigiKey 'Active' | 463 in stock, 12 wk, $3.067 @10 | No IP rating listed |
| **DROPPED** | Amphenol RF 112404 (the PCB jack the original research used) | not rechecked | EUR 2.57 @10 (Master) [V-OP], old | PCB jack, not a panel jack |
| **DROPPED** | Telegartner 100021254 BNC cap with chain | DigiKey **Marketplace** listing (100 pcs held by Telegartner Inc, purchase limit once per 30 days; digikey.fr says 'no longer available at DigiKey'; Telegartner's site returned 403); TME 28 pcs in bags of 5, USD 6.00 @1+ | | Breaks the owner's rule against single-source marketplace parts |
| Not individually opened | GCT RFCT-BNC-CAP-GS-2 (0 stock), Hirose JCW-159/U(40) (4 in stock, USD 46.42) | listed Active on the DigiKey results page | | Other chained BNC jack caps seen by the lifecycle check; not evaluated |
| Alternative (original research) | SMA edge-launch Amphenol RF 132289 | not rechecked | EUR 5.95 @10 (Master) [V-OP], old | BNC is cheaper and sturdier for repeated Yagi attach/detach |
| **OPEN**: feed coax / balun | RG174 coax (815 mm RG174 balun in the sniffer manual's 3-element 121 MHz design, cited in `02-signal-and-rf.md` as [MAN p.17]) | no part number, supplier, price or lifecycle status selected or checked | n/a | Row added so the BOM is complete: the antenna-side coax, its BNC plug and the balun are unspecified and stay an OPEN item (reassessment owner list). Mark every figure here as a placeholder until a part is chosen |

Spray and immersion test of the assembled case is needed with the cap on and with the antenna plug mated (bench test).

### Enclosure (owner limit: 100 x 100 mm footprint)

| Option | Part | Size | Price | Notes |
|---|---|---|---|---|
| ABS handheld (lifecycle not checked) | Hammond 1593QBK | 4.4 x 2.6 x 1.1 in (~112 x 66 mm) | EUR 3.92 @10 (Hawk) [V-OP] | **Exceeds the 100 mm limit** (112 mm). Not used in the roll-up |
| ABS soft-touch handheld | Hammond 1553DBK | 5.80 x 3.50 x 0.98 in (~147 x 89 mm) | EUR 6.59 @10 (Hawk) [V-OP] | **Exceeds the limit** (147 mm). Not used |
| Small ABS | Hammond 1551KBK | 81 x 40 x 20 mm | EUR 1.65 @10 (Hawk) [V-OP] | Within the limit but far too small (display + speaker + 2 cells + antenna connector) |
| **FINAL (route)**: **3D-printed case, up to 100 x 100 mm**, O-ring door | JLC3DP service, or own FDM (PETG/ASA) | custom; "From $1.00" MJF PA12 (3 days), SLA "From $0.30" (2 days), FDM "From $1.00" (3 days) are start prices only ([jlc3dp.com](https://jlc3dp.com/)) | **cost unresolved**: no quote for a real ~100 x 100 x 30 mm shell was obtained (needs a model upload); placeholder EUR 3-15 per case (unverified: filament only, about EUR 1-3, on an owned printer; a JLC3DP order is more) | The compliant path. Holders for the tape-Yagi and the AA/AAA cells, gasketed battery door, switch, button, display, speaker, vent and BNC cut-outs (LED cut-outs only for the fallback display). No sealing verified (IP rating unverified); design the case so the largest internal dimension is below 100 mm |

Catalogue cases found by the reassessment (status, stock, lead time and USD price: [DK] 2026-12-13; Hammond datasheets returned 403 and were not read):

| Role | Part | Size / rating | Lifecycle / stock / lead time / price | Notes |
|---|---|---|---|---|
| BACKUP (sealed prototype only) | Hammond 1554MPB1 | 88.9 x 88.9 x 60.96 mm, IP66, NEMA 4/4X/12/13, polycarbonate | DigiKey 'Active'; 70 in stock plus 727 at the factory; 4 wk; **$19.487 @10 (USD)** (EUR 17.907 quoted earlier not reproduced) | **Does NOT fit the 90 x 90 mm PCB** (it forces a PCB of about 75 mm, owner decision 4). Internal volume and wall thickness for the vent and BNC not verified. Buy 1-2 and measure the inside before any PCB order |
| Not suitable | Hammond 1557BAGY | 80 x 80 x 60 mm, IP66, polycarbonate, 3.00 mm wall, described 'hand held' | DigiKey 'Active'; 10 in stock plus 339 at the factory; 4 wk; $13.28 @10 (USD) (EUR 12.205 not reproduced) | Smaller still: **too small for the 90 x 90 mm PCB**; only 10 in stock, a batch needs factory stock |

The **Hammond cases do not fit the 90 x 90 mm PCB** (architecture decision 9: 90 x 90 mm PCB in a 100 x 100 mm sealed case). No catalogue case is verified to be both <= 100 x 100 mm and large enough for it, so the final route is the 3D-printed shell with an O-ring door, with an NBR or EPDM O-ring (the Sharp display spec bans chloroprene and oxime-cure silicone near the polarizer; the O-ring has no MPN). No printed-case supplier, quote or IP evidence is verified (confidence low). Seal points to list in the design: door O-ring, BNC (rating unverified), display window, speaker, vent and lid seam; switch and buttons (the IP67 rating is the component's, not the printed case; for the Knitter switches it is also unverified). Bench: print and spray-test a door.

## 6. PCB fabrication and assembly (10-15 boards)

| Provider | Facts read from site | Notes |
|---|---|---|
| JLCPCB (PCB + SMT) | PCB "From $2.00 / 5 pcs", assembly "From $8.00", "$8 setup + $0.0016 per solder joint", min 2 boards; Economic assembly: 2-50 pcs, 2/4/6 layers, min 0402, 0.4 mm pin pitch, 1-3 days build; Standard: 2-80,000 pcs ([pricing](https://jlcpcb.com/pcb-assembly), [capabilities](https://jlcpcb.com/capabilities/pcb-assembly-capabilities)) | Stencil ($1.53 Economic), extended-part loading ($3.07 each) and other fees are in section 10.1; shipping and customs are not published (section 10.4-10.5). LCSC-stocked parts avoid sourcing fees. X-ray inspection is added for BGA/QFN/LGA parts: $0.82 per such component for 11-50 pcs, i.e. about $12 for 15 boards with one QFN MCU, not included in the section 10.1 worked example (avoid QFN or accept it). Hand-soldered parts (through-hole like BNC/speaker): $3.58 per order, or solder them yourself |
| PCBWay | "$29 for 20 pcs PCBA" advertised entry price; stencil $10 (190x290 mm area), "$15/pcs" shown elsewhere (contradictory on page); 3-5 day lead time ([pcbway.com](https://www.pcbway.com/pcb-assembly.html)) | Turnkey / kitted / hybrid options. Ask for an actual quote |
| AISLER (DE, EU production) | PCBs "start at EUR 14.20", 1 business day; min order 3; 2-layer HASL Budget EUR 12.00 job fee + EUR 0.067/cm2; stencil EUR 5.00 + 0.095/cm2; assembly "Amazing Assembly" 6 business days; EUR 15 per customer-supplied part ([pricing](https://community.aisler.net/t/our-simple-pricing)) | EU shipping/VAT without customs. Per-task assembly fees only via their calculator. Likely 3-5x the cost of JLCPCB for a 15-pc batch (estimate, unverified) |
| Eurocircuits | page not reachable (404) | Not assessed |

Per-unit PCBA estimate for 15 units, excluding parts, JLCPCB Economic assembly. The fee table is now read from the [JLCPCB price page](https://jlcpcb.com/help/article/pcb-assembly-price) (details in section 10); the totals are my arithmetic: 10 extended part types and ~150 joints give $48 per run (~$3.20 per board); 15 extended types and ~200 joints give $65 (~$4.30 per board). Add the bare PCB (headline "From $2.00 / 5 pcs"; actual price for the real board size and 15 pcs not read, unverified), shipping and French import VAT/duty (section 10).

## 7. Per-unit cost roll-up (2 x AA/AAA, buck-boost, 100 x 100 mm case; excluding the RF front-end)

**STALE in part (pre-reassessment).** The table below uses the original Octopart EUR figures and the original part picks (STM32U083, CMS0201KLX-class speaker, 112404, a C&K slide switch). Section 7.1 re-prices the final-design parts in USD from DigiKey; the subtotals below have NOT been recomputed.

This build meets the owner's limits: regulated 3.3 V via a buck-boost (all chemistries), no charger/USB-C/jack, 3D-printed case up to 100 x 100 mm, side-by-side cells. Currency mixed, EUR ~= USD at this precision; prices at the ~10-unit break from the sections above. The RF receiver chain is **not included**. The sealed Bulgin AA holder and the 112/147 mm Hammond cases are excluded because they exceed 100 mm.

| Block | Minimal (LED bar, buzzer, RP2040, AAA) | Mid (memory LCD, speaker, STM32U083, AAA/AA side by side) |
|---|---|---|
| MCU (+ flash for RP2040) | 1.0 + ~0.5 flash | 2.9 |
| Display | 3.0 (DC-10EWA) | 8.9 (LS013B7DH03) |
| Audio (amp + speaker/buzzer; no jack) | 0.3 + 1.9 = 2.2 | 0.3 + 5.6 = 5.9 |
| Buck-boost TPS63900 + 2.2 uH inductor + 22 uF/10 uF caps | ~2.6 (**unverified**: converter price about EUR 2 estimated, aggregator blocked) | ~2.6 (same) |
| Battery holder / gasketed door | 1.6 (Keystone 2468RB) + ~1-3 (door gasket, estimate) | 1.5 (2462RB, if it takes the cells side by side: unverified) + ~1-3 |
| Connector (BNC) | 2.6 | 2.6 |
| Enclosure, 3D-printed <= 100 x 100 mm | **unresolved**: placeholder 3-15 | **unresolved**: placeholder 3-15 |
| Passives, LEDs, misc (no USB-C) | ~2-4 (estimate) | ~2-4 (estimate) |
| PCB + SMT assembly fees (JLCPCB, section 10.7, pre-reassessment; bare PCB price unverified) | ~3-6 | ~3-6 |
| Channel switch (SPDT, both throws wired) + indicator (section 9) | ~1-3 | ~1-3 |
| **Subtotal without antenna and RF** | **~23-45** | **~34-55** |
| Antenna (DIY tape/aluminium Yagi, estimate) | ~15-35 | ~15-35 |
| **With antenna, before RF** | **~38-80** | **~49-90** |

Rough per-unit range: **about EUR/USD 38-90 per unit including a DIY antenna, excluding the RF chain**; batch of 15: roughly EUR 570-1,350 before RF. The width of the range is mostly the unresolved enclosure cost (EUR 3-15) and the DIY antenna (EUR 15-35). A boost-only part (4.1b) would save about EUR 1-2 per unit but only if the chemistry is restricted to alkaline/NiMH; a TPS63802 instead of the TPS63900 adds true load disconnect (price unverified).

### 7.1 Final-design price update (USD, DigiKey [DK] 2026-12-13, price at 10 pieces unless noted; excluding the RF chain, cells and antenna)

| Block | Final-design part | USD per unit | Stock / lead time ([DK]) |
|---|---|---|---|
| MCU | STM32U073KCU6 (was EUR 2.9 for the U083) | 3.117 | 5,956, 52 wk |
| Display | LS013B7DH03 (was EUR 8.9) | 9.60 | 33,295, 28 wk |
| Display FPC connector | Panasonic AYF531035 | 0.745 | 14,875, 17 wk |
| Audio amp | PAM8302AASCR | 0.31 (LCSC @10, earlier [V-LCSC]; DigiKey price not recorded) | DigiKey 60,182, 28 wk |
| Speaker (OPEN) | CMS-405-158N-67 or AS04008PS-4W-WR-R | 3.452 or 5.753 | 553, 18 wk / 3,432, 28 wk |
| Converter | TPS63900DSKR (converter only; inductor and capacitors not priced) | 2.463 | 2,769, 26 wk |
| BNC panel jack | Amphenol 112575 | 2.344 | 3,268, 12 wk |
| BNC cap | Pomona 3839 (price at 1, bulk) | 6.17 | 246, 2 wk |
| Channel switch | Knitter MTE 106 D | 7.213 | 398, 10 wk |
| Buttons (3 per unit) | MEC 3FTH9, 2.934 each at 10 | 8.802 (my arithmetic, 3 x 2.934) | 6,371, 20 wk |
| Vent | Jacob JDAE12PA/SW | 2.856 | 9,879, 12 wk |
| Not priced | holder (Keystone 2462RB, USD price not recorded), O-ring/gasket (no MPN), passives, PCB + SMT fees, enclosure (printed route unquoted; Hammond 1554MPB1 $19.487 only for a sealed prototype), antenna | | |

The rows with a USD price add up to about USD 47-49 per unit (my arithmetic: 47.07 with the CMS-405-158N-67, 49.37 with the AS04008PS), before the unpriced rows. The original Mid subtotal (about EUR/USD 34-55) and total (49-90 with antenna) in the table above therefore **understate** the final design; recompute before quoting a budget.

## 8. Open items / not verified

- Nordic MCU datasheet currents (nRF52832, nRF54L15), STM32L412, RP2040/RP2350 absolute sleep currents (not in datasheet text; need Raspberry Pi hardware design guide or own measurement).
- Sharp LS013B7DH03: the spec LD-26X06A (2014) was read by the ui_mech track (figures in section 2), but the Sharp page and datasheet URL were still not reachable here. Still to confirm: power at the real update rate, VCOM requirement, whether the Panasonic AYF531035 matches the Sharp tail (pad side and thickness), cold behaviour at -20 C.
- JLCPCB shipping time/cost to France and the real bare-PCB price for the final board; PCBWay and AISLER actual quotes for the final BOM; delivery times for LCSC/AliExpress; how the EUR 3 flat duty counts "items".
- Any commercial 121.5 MHz directional antenna and tape-measure Yagi prices; Yagi dimensions must be tuned with a simulation (NEC / 4nec2) and a return-loss measurement.
- Direct Mouser/Farnell prices (aggregator only). DigiKey (US, USD) was read on 2026-12-13 for the final-design parts only ([DK] tags); Mouser, Farnell, TME and LCSC stock is unread for most of them, and no manufacturer lifecycle page was read for them (see `../reassessment.md`, Not verified).
- LED segment current vs sunlight brightness; battery-life estimate needs the real current profile (RF chain + display + amp).
- Power: owner decision on supported chemistry (all, or alkaline/NiMH only); Li-FeS2 fresh-cell voltage from a manufacturer datasheet (Energizer URL 404); TPS63900/TPS63802 LCSC/JLC availability and efficiency at 10-30 mA (DigiKey price and stock now read, section 4.1a); sustained-audio loudness with the chosen speaker; enclosure cost for a <= 100 x 100 mm 3D-printed case (quote with a model); Keystone 2462RB layout (catalog footprint 59.5 x 32.9 mm implies side by side; confirm on the part). Earlier items: boost converter ripple/noise near 121.5 MHz and audio-peak current must be measured; efficiency figures are graph readings; ME2108 vs TLV61220 clone silicon on LCSC unverified; LCSC codes for TPS61221 / TPS61097A / TPS3839 not found; AA/AAA cell prices; sealing test of any DIY door; whether a Hammond battery-compartment variant exists; a sealed 3.5 mm jack (dropped for now).

## 9. Two-channel UI: 121.500 MHz (real) / 121.375 MHz (exercise)

Design rules (my recommendation, not sourced): use a detented 2-position switch so the state is visible and tactile with gloves (not a push-button that cycles); read the switch at boot and continuously, retune on change; give two independent cues (colour + text/number + audio pattern), so the channel is never signalled by colour alone (sunlight, colour blindness); print both frequencies next to the switch.

### Final channel switch, buttons and vent (reassessment; status, stock, lead time and USD price: [DK] 2026-12-13)

No manufacturer page was read for any part in this table (Knitter, E-Switch, MEC, Jacob unread or 403/404). IP ratings are the component's, as listed on DigiKey; none covers the printed case. **Exception:** the IP67 and contact form of the Knitter MTE 106 D and TST 1 D are the proposal's claims and were NOT checked (the lifecycle check read status, stock and lead time only); the E-Switch 200AWMSP1T1A1M2QE is the one switch whose DigiKey description is read as IP67 and SPDT.

| Role | Part | Spec / IP (as listed) | Lifecycle status | Stock / lead time / price | Notes |
|---|---|---|---|---|---|
| **FINAL**: channel switch | Knitter-Switch MTE 106 D | IP67 and SPDT ON-ON: proposal's claim, UNVERIFIED; M6 panel mount | DigiKey 'Active'; the manufacturer discontinuation list covers only the -WW variants (MTE 106 D-WW), not this part | 398 in stock, 10 wk, **$7.213 @10 (USD)** (EUR 6.628 not reproduced) | The contact form (SPDT ON-ON, 3 terminals) required by the wiring contract below and the IP67 rating are NOT stated in the sources read: confirm both on the Knitter datasheet before ordering. Lever length for gloves not verified |
| BACKUP switch | E-Switch 200AWMSP1T1A1M2QE | IP67 and SPDT on the DigiKey page (the one DigiKey-verified IP67 SPDT switch here), PCB mount | DigiKey 'Active' | 379 in stock, 12 wk, $3.893 (USD) (EUR 3.577 not reproduced) | PCB mount, so it needs a case-side seal and lever access. e-switch.com returned 403 |
| BACKUP switch | Knitter-Switch TST 1 D | IP67 and SPDT ON-ON: proposal's claim, UNVERIFIED (not stated in the sources read) | DigiKey 'Active' | 387 in stock (DigiKey DE), 10 wk | Same contact-form and IP check |
| **FINAL**: 3 buttons | MEC 3FTH9 under a printed boot | tactile SPST-NO 0.05 A 24 V, IP67 on DigiKey | DigiKey 'Active' | DigiKey 6,371 and TME 5,338 in stock, 20 wk, $2.934 @10 (USD) | The 'Multimec 3F' series name is not verified; mecswitches.com unreachable. IP67 covers the component, not the boot or case |
| BACKUP buttons | MEC 5GSH935 | not read | DigiKey 'Active' | 6,744 in stock, 20 wk | |
| **FINAL**: vent | Jacob JDAE12PA/SW (M12 vent element) | IP66/IP68 on DigiKey. The IP69 and PES membrane claims are NOT confirmed (Jacob site 404): use IP66/IP68 | DigiKey 'Active' (2291-JDAE12PA/SW-ND) | 9,879 in stock, 12 wk, **$2.856 @10 (USD)** | Check the M12x1.5 thread and 12 mm hole against the datasheet; matching locknut Jacob 50.212 PA/SW (USD 0.25, DigiKey related items). Not validated as the hydrogen vent for the alkaline compartment: no vent part is validated for that |
| **DROPPED** | C&K L102011SS03QE, C&K 7101SYCQE | no IP rating listed on either | L102011SS03QE not stocked at DigiKey (15 wk); both were priced via Octopart in the original research | | Superseded by MTE 106 D / 200AWMSP1T1A1M2QE. The panel-slide and toggle rows below are kept only for their sourced figures |
| **DROPPED** | C&K 1101M1S3ZGE3 (this file) | | | | Its MPN spelling differs from the audit's 1101M1S3ZQE3 in `../parts-lifecycle.md` and is unresolved; irrelevant because the part is not in the final design |

### Switch candidates (original research, SUPERSEDED by the table above where they overlap)

| Option | Part | Spec | Price | Notes |
|---|---|---|---|---|
| Panel toggle (EU, branded) | C&K 7101SYCQE | SPDT ON-ON, PC pins, threaded bushing, 5 A / 250 VAC (Octopart description) | Sager EUR 6.77 @1-10, 6.33 @100 [V-OP]; stock 40 (Sager), more elsewhere | Large lever = glove-friendly. Sealing/IP rating **not verified** (manufacturer pages returned 403/redirect); check the 7000-series datasheet and the optional seal/boot before relying on "waterproof" |
| Miniature toggle | NKK M2012SS1W01 (**OBSOLETE** per DigiKey 'Part Status', do not use; see `../parts-lifecycle.md`) | lever, solder terminals, 6 A (Octopart) | Heilind EUR 3.62 (1 pc) [V-OP]; other listings are outliers (EUR 92.74) | Sealing **not verified** |
| Waterproof-claimed toggle (AliExpress) | miniature MTS-102-type SPDT ON-ON (3 pins) with waterproof cap, 6 A 125 VAC | listing says "capuchon etanche" | EUR 3.69 for 5 pcs (about EUR 0.74 each); another listing: IP67 toggle, SPDT option, EUR 2.69 per piece [seen 2026-12-13 on AliExpress search page; unverified: option selection, quality and IP rating] | **Order the SPDT ON-ON option** (listings sell SPST/SPDT/DPDT and ON-OFF-ON variants under one price; check the 3-pin ON-ON variant on arrival). "Waterproof" is a marketing claim here |
| Tiny slide switch | XKB SS-12D10L5 (LCSC C319012) | SPDT, 13 mm, through-hole | $0.24 @50 [V-LCSC], stock 7,210; JLC Extended | Cheap but small: poor with gloves, not sealed |
| SMD slide | SHOU HAN MSK12C02 (LCSC C431540) | SPDT, 8 mm, SMD | $0.052 @10 [V-LCSC], stock 236,180; JLC Extended | Too small for gloves; only for a bench build |

Making a cheap switch waterproof-ish: mount behind a printed cover with a silicone/rubber boot or o-ring gasket (design option, unverified) rather than relying on the switch seal.

### Indicator candidates

| Option | Part | Spec | Price | Notes |
|---|---|---|---|---|
| Bi-colour LED, 5 mm | Kingbright L-59EGW | high-efficiency green + red, 60 deg, 20 mA (Octopart) | Farnell EUR 0.43 @10, Newark EUR 0.20 @1000 [V-OP]; stock 27,087 (Farnell) | Red = one channel, green = other; run at 2-5 mA for battery life (my estimate) |
| Bi-colour LED, 5 mm | Kingbright WP59EGW | red/green, diffused, T-1 3/4 | Mouser EUR 0.28 @10 [V-OP]; stock 31,310 | Cheapest EU option |
| Numeric label | Kingbright SC56-11EWA, 3 digits | 0.56" red 7-segment | EUR ~1.4 each @10 [V-OP], ~EUR 4 for 3 digits | Shows "500" / "375" (the last three digits of the frequency): unambiguous, readable in sun |
| Two labelled single LEDs | any 3-5 mm LED + printed legend | | cents | Most robust: position (left/right) plus label, no colour reliance |
| Memory LCD text | Sharp LS013B7DH03 (section 2) | 128x128 | EUR 8.90 @10 [V-OP] | Large "REEL / EXERCICE" label; only if this display is chosen anyway |

Recommended minimum (original research): SPDT ON-ON switch wired to two inputs + bi-colour LED + 3-digit 7-seg ("500"/"375") + different power-up beep count per channel (cost ~EUR 3-9 per unit). **Superseded for the final design**: the Sharp LS013B7DH03 (section 2) shows the channel banner, so these LED and 7-segment parts are only needed for the fallback display. Lifecycle status was not re-read for them, except Kingbright WP59EGW, which the verifier read as Active at DigiKey.fr with 19,625 in stock (second-hand, 2026-12-13).

### Detented 2-position slide switches (panel mount)

Slide switches ON-ON have two mechanical detents, so the lever position is the channel. Sealing is **not verified for any of these** (no datasheet reachable: C&K/Littelfuse and NKK pages returned 403/redirect; Octopart descriptions carry no IP rating). Treat "sealed" as a requirement to confirm on the datasheet, or achieve it with the enclosure (gasket/boot behind a printed lever cover, design option, unverified).

| Part | Spec (Octopart description) | Price | Notes |
|---|---|---|---|
| C&K L102011SS03QE | slide, ON-ON, SPDT, 4 A 250 VAC / 125 VDC, solder lug, **panel mount** | Mouser EUR 4.38 @10, 3.94 @100 (stock 16 at Mouser; 0 at Heilind/Sager at fetch time) [V-OP] | Best fit to "detented slide, panel mount" for gloves; low stock, confirm availability |
| C&K 1101M1S3ZGE3 | slide, ON-NONE-ON, SPDT, 6 A 250 VAC / 28 VDC, solder lug, panel mount | about EUR 3.55 (Octopart headline price) [V-OP] | 1101 is a panel slide family; sealing not verified |
| C&K OS102011MS2QN1 | slide, ON-ON, SPDT, through hole, 100 mA | EUR 0.42 @10 (Sager), RS EUR 0.66 [V-OP]; stock 21,675 Future | PCB-mounted miniature, not glove-friendly, not sealed |
| C&K JS102011SAQN / JS202011CQN | SPDT / DPDT slide, THT, 0.6 A 6 V | EUR 0.38-0.44 [V-OP] | Miniature; small lever |
| E-Switch EG1218 | slide SPDT, 200 mA 30 V, THT | TME EUR 0.53 @10 [V-OP] | Cheap PCB slide; 3D-print a bigger lever cap, not sealed |
| XKB SS-12D10L5 (LCSC C319012) | SPDT, 13 mm, THT | $0.24 @50 [V-LCSC] | JLC Extended; same remarks |

**Switch wiring contract (firmware requirement, from the review):** use an SPDT switch with the common terminal to GND and **both throws wired to two separate MCU inputs** (internal or external pull-ups). Valid states: exactly one input low (throw A low = one channel, throw B low = the other). Both high (open wire, broken contact, or an ON-OFF-ON centre position) or both low (short) is **Unknown**: the firmware must show an error/invalid-channel indication and not assume either channel. An SPST switch or a single GPIO is not acceptable, because an open wire would read as a valid position. Pin count: the Octopart descriptions of the original-research parts below say SPDT (3 terminals), but of the final-design parts only the E-Switch 200AWMSP1T1A1M2QE has SPDT stated in the DigiKey description. The contact form (and so the pin count) of the Knitter MTE 106 D and TST 1 D is unconfirmed: check it before the PCB footprint is fixed.

Recommendation (original research, **SUPERSEDED**): C&K L102011SS03QE (or the AliExpress SPDT ON-ON toggle for lowest cost, unverified IP); with a miniature slide, add a larger printed lever cap. The final design uses the Knitter MTE 106 D (table at the start of this section; its IP67 and SPDT are unverified) because L102011SS03QE has no IP rating and is not stocked at DigiKey.

## 10. China sourcing (LCSC, JLCPCB, AliExpress/Taobao class)

### 10.1 JLCPCB assembly fees (read from [JLCPCB price page](https://jlcpcb.com/help/article/pcb-assembly-price), USD, may change with FX)

| Fee | Economic (2-50 pcs, 2/4/6 layers, min 0402) | Standard |
|---|---|---|
| Setup | $8.18 | $25.56 single-side / $51.12 double-side |
| Stencil | $1.53 | $8.21 / $16.42 |
| Feeder loading, **extended** part | **$3.07** (the page does not say "per unique part"; I assume per extended part type) | $1.53 basic/extended |
| Feeder loading, **basic** / preferred part | none listed on the page (no extra fee) | |
| SMT joints | $0.0016 per joint | $0.0016 (1-50k joints) |
| Hand-soldering labour | $3.58 per order | same |
| Confirm placement | $0.45 | |
| X-ray (BGA/QFN/LGA parts) | per component: $1.64 (1-10 pcs), $0.82 (11-50 pcs) | same |
| Packing | free | $0.50 + area-based |

Consigned parts (you ship parts to JLC from outside mainland China): import duty at JLC's rate, import VAT 13 % refundable, handling 2 % non-refundable with minimum USD 10 per shipment ([JLC consign article](https://jlcpcb.com/help/article/how-to-consign-parts-to-jlcpcb)). Avoid consigning for a 15-unit run. Economic build time 1-3 days (verified, capabilities page). Stencil surcharges apply in some cases ([JLC stencil article](https://jlcpcb.com/help/article/when-will-additional-charges-apply-to-smt-stencils)).

Worked example (my arithmetic, Economic, 15 boards): 10 extended types + ~150 joints = 8.18 + 1.53 + 30.70 + 3.60 + 3.58 + 0.45 = $48.04 (~$3.20/board). 15 extended types + ~200 joints = $64.59 (~$4.30/board). **Each extended part type costs about $3.07 per order, i.e. ~$0.20/board at 15 boards, so minimise the number of distinct extended parts.**

### 10.2 Basic vs Extended status of candidate parts (read from jlcpcb.com/partdetail pages on 2026-12-13; the library changes)

| LCSC # | Part | JLC class |
|---|---|---|
| C2040 | RP2040 | Extended |
| C97521 | W25Q128JVSIQ flash | **Basic** |
| C113367 | PAM8302AASCR | Extended |
| C236803 | ME2108A33PG boost | Extended |
| C47117507 / C49208391 | TLV61220 second-source clones (Tech Public / MSKSEMI) | Extended / Extended |
| C107856 | LTC3525ESC6-3.3#PBF | Extended |
| C2838502 | ESP32-C3-MINI-1-N4 | Extended |
| C190794 | NRF52840-QIAA-R | Extended |
| C319012 / C431540 | slide switches SS-12D10L5 / MSK12C02 | Extended / Extended |
| C1525, C25744, C15850, C19702, C14663 | 100 nF 0402, 10 k 0402, 10 uF 0805, 10 uF 0603, 100 nF 0603 | Basic (all five) |

Practical consequence: with the charger, protection and USB-C parts gone, a typical BOM is ~3-6 extended types (MCU, boost converter, audio amp, optional SMD switch/supervisor) = about $9-18 per order. Standard 0402/0603 R/C are basic. Parts that are not in the JLC library need consigning or hand soldering.

### 10.3 Cheapest verified option per block (EU vs China)

Prices ex-VAT, 10-piece break unless noted. "Cheapest" is among options verified in this session only.

| Block | China option | EU/authorised option | Cheapest verified |
|---|---|---|---|
| RP2040 | LCSC C2040 $1.01 [V-LCSC] | Mouser SC0914(13) EUR 0.649 [V-OP] | EU (before shipping: China pays shipping + import VAT on top; EU ships from a French/EU warehouse, shipping terms unverified) |
| RP2350A | not checked | Mouser EUR 0.835, TME EUR 0.97 @10 [V-OP] | EU (only verified) |
| ESP32-C3 module | LCSC C2838502 (N4) $2.79 [V-LCSC] | TME H4 variant EUR 2.43 @10 [V-OP] | roughly equal; EU avoids import charges |
| STM32U083KCU6 (**SUPERSEDED, not buyable**) -> STM32U073KCU6 (final) | LCSC code not found (LCSC page unreadable for the U073 too) | U083: Farnell EUR 2.71 @10 [V-OP], old. U073KCU6: DigiKey $3.117 @10, 5,956 in stock, 52 wk; TME 0 [DK]; Mouser, Farnell unread | DigiKey (only verified source for the U073) |
| Amp PAM8302A | LCSC $0.31 [V-LCSC] | TPA2005D1 Mouser EUR 0.79 [V-OP] (different part) | LCSC |
| 3.3 V converter | boost-only ME2108A33PG $0.095 @5, $0.074 @50 [V-LCSC] (all-lithium chemistries not supported, section 4.0) | buck-boost TPS63900DSKR $2.463 @10 / TPS63802DLAR $2.549 @10 (USD, DigiKey [DK] 2026-12-13); boost-only TLV61220DBVR EUR 0.39 @1, TPS61097A-33DBVR EUR 1.20 @1 [V-OP] | boost-only ME2108 only if chemistry is restricted; otherwise TI buck-boost (EU) |
| Toggle switch (SPDT, glove-friendly) | AliExpress MTS-102-type SPDT ON-ON with cap, EUR 3.69 per 5 (unverified IP and variant) | C&K 7101SYCQE EUR 6.77 (**DROPPED**, no IP rating). Final: Knitter MTE 106 D $7.213 @10 (IP67 and SPDT unverified, proposal's claim; 398 in stock, 10 wk) [DK] | Final design is the MTE 106 D (marketplace parts excluded by the owner's rule, IP unverified) |
| Bi-colour LED | not checked | WP59EGW Mouser EUR 0.28 @10 | EU (only verified) |
| Battery holder | not checked | Keystone 2462RB (AA, **FINAL**; DigiKey 502 in stock, 14 wk [DK]) EUR 1.47 / 2468RB (AAA, **not supported**) EUR 1.61 @10 TME; Bulgin BXS012/1 sealed EUR 15.20 @10 TME [V-OP] (108.5-120.4 mm long: exceeds the 100 mm limit) | EU (only verified) |
| AA/AAA cells | not recommended from marketplaces | buy branded cells locally; price unverified | EU |
| BNC jack | not checked | Amphenol 112404 EUR 2.57 @10 [V-OP] (**DROPPED**, PCB jack). Final: Amphenol 112575 $2.344 @10, 3,268 in stock, 12 wk [DK] | DigiKey (only verified) |
| Enclosure (<= 100 x 100 mm) | JLC3DP "from $0.30 / $1.00" start prices [jlc3dp.com]; real quote needed | Hammond 1593QBK / 1553DBK exceed 100 mm; Hammond 1554MPB1 ($19.487 @10 [DK]) and 1557BAGY fit 100 mm but not the 90 x 90 mm PCB; no compliant COTS verified | 3D print (cost unresolved) |
| PCB + SMT | JLCPCB (section 10.1) | AISLER (section 6), not cost-comparable at 15 pcs | JLCPCB (EU assembly quote not obtained) |

### 10.4 Delivery time to France

All figures are unverified: the LCSC and JLCPCB shipping pages fetched in this session list carriers (LCSC: DHL, UPS, FedEx, SF Express, Belgium Post, Global Direct Standard Line, Registered Mail, 4PX) but no transit times, and the JLCPCB shipping page shows "--" for times and says the final cost is confirmed at checkout. Verified only: JLCPCB Economic assembly build time 1-3 days, Standard 4+ days. Plan for roughly one to two weeks door to door by express courier from LCSC/JLCPCB and several weeks for AliExpress standard shipping (planning assumption from general experience, not sourced), and get the real figures from the LCSC/JLCPCB checkout calculators for France and your parcel weight.

### 10.5 Customs and VAT on a 10-15 unit order into France

Verified from sources:
- The EU abolished the EUR 150 customs-duty exemption on 1 July 2026. A temporary EUR 3 flat duty applies per item on low-value consignments (up to EUR 150), until 1 July 2028. A separate EUR 2 Union handling fee on small parcels starts 1 November 2026 (scope and exact definition not on the page read) ([EC customs reform page](https://taxation-customs.ec.europa.eu/customs/eu-customs-reform_en)).
- IOSS (consignments up to EUR 150): if the seller is IOSS-registered, VAT is collected at checkout and the carrier charges no clearance fee; otherwise the buyer pays VAT at import and may be charged a carrier handling fee; customs can add VAT and a clearance fee ([Wikipedia: Import One-Stop Shop](https://en.wikipedia.org/wiki/Import_One-Stop_Shop); this article predates the 2026 duty change, so the duty part is superseded by the EC page above).
- LCSC: the customer pays all duties, taxes and courier surcharges; the page does not mention IOSS or DDP; if the customer refuses to pay, return shipping is deducted from the refund ([LCSC customs article](https://www.lcsc.com/help-center/shipping-delivering/customs-duties-taxes)).
- JLCPCB: the shipping page warns about customs delays and says nothing on duties, VAT, IOSS or DDP.

Not verified / my reading:
- French standard VAT rate is 20 % (general knowledge, not fetched). EU authorised distributors (Mouser, Farnell, TME) also add 20 % VAT for consumers, so VAT does not distinguish the two routes; what China adds is shipping, duty, a possible carrier handling fee and the risk of delay.
- "Per item" for the EUR 3 duty is, I believe, per distinct tariff line in a parcel, not per component, but I could not confirm this. Ask the carrier. Parcels over EUR 150 follow the normal tariff (many ICs are 0 %, unverified), plus import VAT.
- Rough landed-cost uplift for a China order: +20 % VAT, + EUR 3-ish duty per tariff line, + courier handling fee (carrier-specific, unverified), + shipping; I'd budget +30 % on the goods value (estimate). A 15-board JLC assembled order (boards + parts, maybe USD 225-600) will exceed EUR 150, so expect normal import VAT plus carrier disbursement fee. Whether the VAT is recoverable depends on who is buying (a VAT-registered entity vs an association or individual): ask the treasurer.

### 10.6 Counterfeit and quality risk

- Verified warning: the RTL-SDR Blog page says counterfeit dongles are sold under their brand on eBay and AliExpress, often below market price, using lower-quality components; their genuine products are sold via their webstore, Amazon, eBay and AliExpress official stores, and the V4L dongle is listed at $37.95 ($47.95 with the dipole kit) ([rtl-sdr.com](https://www.rtl-sdr.com/buy-rtl-sdr-dvb-t-dongles/)). A dongle is a possible RF-module reference but not a 121.5 MHz-specific design.
- JLCPCB states its components are "100 % genuine, traceable from authorized distributors" (vendor claim, on its assembly page).
- My recommendation (general practice, not sourced here): buy RF ICs, MCUs, boost/power ICs and batteries only from LCSC, JLC's in-house library, or authorised distributors (Mouser, Farnell, DigiKey, TME); use AliExpress/Taobao-class for switches, LEDs, enclosures, cables and connectors, where a bad unit is cheap and detectable on the bench; test a sample of every marketplace RF module (noise floor, sensitivity) before building 15. Do not buy AA/AAA cells on marketplaces (overstated capacity is common, unverified here); buy branded cells locally. Clone ICs: LCSC lists the TLV61220 under Tech Public and MSKSEMI part numbers (and MSMCP1640T-I/CHY, a MSKSEMI part named after the Microchip MCP1640): pin-compatible second sources, not the original silicon, so test Iq, start-up voltage and ripple on a sample before building 15 (specs unverified). The genuine Microne ME2108A33PG is a different design (non-synchronous PFM).
- Taobao: its search page returned an empty 40 kB shell here, so no Taobao price is verified; use an agent service only for non-RF accessories.

### 10.7 Basic/Extended fees for the current recommended part list (2 x AA/AAA power, RF chain excluded)

**PRE-REASSESSMENT, not re-derived.** The fee example below was computed for the RP2040 variant with the original parts (RP2040 plus flash and crystal, ME2108 boost, PAM8302A) and is NOT valid for the final design (STM32U073KCU6, TPS63900, ADE-1L+, SiT8008, Si4732; LCSC codes and JLC classes unread). Do not quote its totals; re-derive it once the final BOM has LCSC codes and JLC classes.

Part list assumed (RP2040 variant of section 1; swap the MCU row for the final STM32U073KCU6: its LCSC code was not found and the LCSC page returned no product data, so its JLC class is unverified). JLC class read from jlcpcb.com/partdetail on 2026-12-13. Charger, protection, USB-C and LDO rows from the earlier 18650 plan are removed.

| Function | Part (LCSC #) | JLC class | LCSC price [V-LCSC] | Placed by JLC? |
|---|---|---|---|---|
| MCU | RP2040 (C2040) | Extended | $1.01 @10 | yes (LQFN-56, X-ray applies) |
| Flash | W25Q128JVSIQ (C97521) | **Basic** | $1.83 @10 | yes (16 MB is oversized; a smaller flash would be cheaper, unverified) |
| Crystal 12 MHz | X322512MSB4SI (C9002) | **Basic** | $0.09 @5 | yes |
| 3.3 V converter | boost-only alternative ME2108A33PG (C236803) | Extended | $0.095 @5 | yes (SOT-89-3); the baseline buck-boost (TPS63900DSK, WSON-10 2.5 x 2.5 mm) has no LCSC/JLC code found: class unverified, assume Extended and consigned/hand-placed risk |
| Schottky diode | SS34 (C8678) | **Basic** | $0.035 @20 | yes |
| Audio amp | PAM8302AASCR (C113367) | Extended | $0.31 @10 | yes |
| Misc. basic | 0402/0603 R/C (C1525, C25744, C14663...), red 0805 LED NCD0805R1 (C84256), AO3400A (C20917) | Basic | cents | yes |
| Inductor 33 uH, 100 uF tantalum | not looked up (LCSC codes unverified) | unknown | unverified | check before ordering; if Extended each type adds $3.07 |
| Channel switch (panel slide), BNC, speaker, battery holder, 7-seg, bi-colour LED, buzzer | EU/AliExpress parts (sections 3-5, 9) | not in the JLC library | n/a | no: hand-solder ($3.58 per order at JLC, or solder yourself) |

Fees for 15 boards, JLCPCB Economic (my arithmetic on the section 10.1 table): 3 extended types (RP2040, ME2108A33PG, PAM8302A) x $3.07 = $9.21; setup $8.18; stencil $1.53; ~110 joints x 15 x $0.0016 = $2.64; hand-soldering $3.58; confirm placement $0.45; X-ray on the QFN MCU 15 x $0.82 = $12.30. Total ~$37.89, about **$2.50 per board** (was $3.40 with the charger, protection, USB-C and LDO parts); without the X-ray line ~$25.59, $1.70 per board. LCSC parts on the list sum to about $3.9 per board (RP2040 1.01 + flash 1.83 + crystal 0.09 + boost 0.10 + diode 0.04 + amp 0.31 + passives about 0.5). An inductor and tantalum capacitor type that is Extended would add $3.07 each per run. The R1 receiver parts chosen in section 12 (ADE-1L+, SiT8008, Si4732-A10-GS, optional LNA) are not in this list: their JLC class was not read, so expect more extended types and possibly more X-ray lines (not computed).

Delivery to France and customs/VAT for this order: see sections 10.4 and 10.5 (delivery unverified; verified rules there). Rough size (pre-reassessment parts, see the note at the top of this section): about 15 x ($2.5 fees + $3.9 LCSC parts + $2-5 bare PCB, unverified) = $125-175 for the JLC/LCSC portion alone, close to the EUR 150 line (value of the whole parcel, including shipping, decides which tariff rule applies; confirm with the carrier). Having JLCPCB source the LCSC parts inside the assembly order means one parcel, versus a separate LCSC parts parcel that would carry its own handling fee.

## 11. Display ranking against the channel-banner requirement

Requirement (from the lead): the engaged channel must be obvious at a glance, ideally a large (e.g. hatched) banner for the exercise channel 121.375 MHz, so the display must be pixel-addressable or at least show a distinct pattern. Ranking, best first. Verified facts are tagged; sunlight and OLED claims are unverified general knowledge.

| Rank | Option | Can show a hatched banner? | Live RSSI bar? | Sun | Power | Price @10 | Verdict |
|---|---|---|---|---|---|---|---|
| 1 | Sharp memory LCD LS013B7DH03 128x128 | yes, full-graphics (1.28", 128x128) | yes, fast | reflective, no backlight; sibling module "daylight readable" [Adafruit 1393] | sibling: 12 uW at 1 Hz refresh [Adafruit 1393]; LS013B7DH03 itself 12 uW typ / 50 uW at 1 Hz per the Sharp spec LD-26X06A (reassessment) | **FINAL.** [DK] 2026-12-13: $9.60 @10 (USD), 33,295 in stock, 28 wk, DigiKey 'Active' (older: DigiKey EUR 8.90 [V-OP]) | Best fit: banner + bar + text on one part. Needs ~1 Hz VCOM toggle and a 3.3 V SPI-like interface |
| 2 | E-paper 1.54" 200x200 (Waveshare) | yes, graphics | poor: 0.3 s partial refresh, 2 s full [Waveshare page] | readable in sun (general, unverified) | refresh 26.4 mW, standby < 0.017 mW [Waveshare page] | $8.79 [Waveshare page] | Ideal for the static channel banner (changes only on switch flip); pair with a cheap LED bar for live RSSI: costs +EUR 3, two display systems |
| 3 | OLED 0.96" SSD1306 128x64 | yes, graphics | yes | poor in direct sun (unverified) | higher (unverified) | modules a few EUR (unverified); Adafruit 938 EUR 18.50 | Works, but sunlight and current make it a weak outdoor choice |
| 4 | Bi-colour LED + 3-digit 7-seg ("500"/"375") + LED bar | no hatched banner, but distinct colour + digits + position | yes (bar) | good | low (mA when lit, unverified) | LED EUR 0.28 + 7-seg ~EUR 4 + bar EUR 3.00 [V-OP] | Meets "obvious channel" with redundancy, fails a literal hatched-banner requirement; cheapest |
| 5 | Plain LED bar only | no | yes | good | low | EUR 3.00 | Does not satisfy the channel requirement (confirmed by the lead) |

Recommendation: rank 1 (memory LCD), because a single part shows the banner, live bar and numeric bearing, and it has the lowest verified power. Fallback if a LS013B7DH03 supply or datasheet issue appears: rank 4 (cheap, robust, still unambiguous). Open items for rank 1 (reassessment): the Sharp page is unread; power at the real update rate (the spec gives 1 Hz only), VCOM requirement, cold behaviour at -20 C and the Sharp tail versus Panasonic AYF531035 pad side are unverified; DigiKey shows 33,295 in stock and 28 weeks, sole source, other distributors 0 in the original reading.

## 12. R1 receiver chain parts (final design, from `../reassessment.md`)

The original scope of this file excluded the RF chain; the reassessment now names the R1 parts, so they are collected here. **Primary receiver R1:** ADE-1L+ down-converter, fixed 100 MHz LO, Si4732 tuner/demodulator/RSSI. **R2 (the SN74CB3Q3253 low-IF chain) is DROPPED.** **R3m is a paper fallback only**, not for the batch board. Nothing here is bench-measured. Status, stock, lead time and USD price are [DK] 2026-12-13; no manufacturer lifecycle page was read for any of these parts (Mini-Circuits 403, ADI and ST timeouts, Skyworks and SiTime 404). Datasheet figures attributed to a "track" are that track's read, which the reviewer could not re-open.

### 12.1 R1 chain

| Role | Part | Spec (source) | Lifecycle status | Stock / lead time / price | Confidence, caveats, bench tests |
|---|---|---|---|---|---|
| **FINAL**: mixer | Mini-Circuits ADE-1L+ | Level 3 (+3 dBm LO), 2-500 MHz; 5.2 dB conversion loss, IP3 +16 dBm (the receiver track's read; minicircuits.com returned 403) | DigiKey 'Active' ([DigiKey](https://www.digikey.com/en/products/result?keywords=ADE-1L%2B)); Mini-Circuits' own lifecycle statement UNREAD | 1,741 in stock, 18 wk, **$9.27 @1 (USD)**; other distributors not read; **single source** (proprietary) | Medium. **Backup: none in stock**: ADE-1LH+ 0 stock (500 expected 24-Dec-2026); PE4140B-Z 0 stock (2,999 expected 26-Jan-2027, LO drive unread, datasheet 404). Buy 25+ ADE-1L+ now. Bench: conversion loss at 100 MHz LO and +3 dBm, LO-to-RF leakage, spurs below |
| **FINAL**: 100 MHz LO | SiTime SIT8008BIF11-33S-100.000000 (3.3 V, +/-20 ppm, standby pin, 2.5 x 2.0 mm) | Standby current 2.1 uA typ / 4.3 uA max with ST = GND, so the LO needs no power switch ([SiT8008 datasheet](https://www.sitime.com/datasheet/SiT8008), pdftotext line 63). Idd is 3.8 mA typ / 4.5 mA max at 20 MHz only; the 100 MHz figure is a plot (Fig. 7) not read numerically | DigiKey 'Active' (re-read); SiTime's lifecycle page returned 404 | 2,729 in stock plus 53,744 factory stock; lead time not listed; **$2.212 @10 (USD)** | Medium; LO current is the weakest number in the budget: plan **8-12 mA** total including the 50-ohm drive (the drive cost of about 7 mA is the reviewer's unverified arithmetic; about 5.5 mA at 100 MHz from the plot is the lifecycle check's reading, unconfirmed). Add a resistive pad plus a fundamental band-pass: a 3.3 V square wave has strong 300 and 500 MHz harmonics. Bench: Idd at 100 MHz with the real pad and mixer, LO level at the mixer, harmonic leakage, standby resume time (about 5 ms per datasheet text), per-unit offset (+/-20 ppm is +/-2 kHz at 100 MHz; calibrate once and store it in firmware) |
| Rejected LO variant | SIT8008BI-73-33E-100.000000 | +/-50 ppm (+/-5 kHz at 100 MHz), output-enable pin with disable current 4.2 mA max, 2.0 x 1.6 mm | DigiKey 'Active' | factory-only stock of 15,714, no warehouse quantity, lead time unknown, $1.623 @10 | **DROPPED**: wrong for the job (a power switch would be needed) |
| **FINAL**: tuner / demod / RSSI | Skyworks Si4732-A10-GS (or -GSR) | IF 21.5 / 21.375 MHz, under the AN332 AM_TUNE_FREQ ceiling of 23 MHz (149-23000 kHz). SW AFC properties as mitigation. AM figures (15.4 mA, 25 uV, 300 mVrms, 6 kHz widest filter) come from the **Si4730/31/34/35-D60 datasheet**; the only Si4732-A10 document is a 2021 data short; no published AM RSSI accuracy | DigiKey 'Active' per the receiver track and the repo audit ([DigiKey](https://www.digikey.com/en/products/detail/skyworks-solutions-inc/SI4732-A10-GS/4576679)); Skyworks lifecycle lookup unreadable, no end-of-life notice seen | 522 in stock, 8 wk, **$4.47 @1 (USD)**; LCSC 123 pcs (thin); **single source**. Buy about 25 | Medium-low. Cold limit: the D60 sheet is rated -20 C. **Backup:** SI4735-D60-GU (24-SSOP, different pinout, needs a board respin): DigiKey 'Active', 247 in stock, 8 wk, $4.677 @10. TEF6686AHN is not a verified substitute (21 MHz AM range unconfirmed). Bench: A1-A5 of `../bench-plan.md`, two-signal blocker test with the real ADE-1L+ front end (RSSI window of at least 35 dB), AGC index with a blocker, AFC pull-in against +/-6 kHz ELT drift plus +/-2 kHz LO error, real AM current at 3.3 V |
| **FINAL**: IF filter | Wideband LC filter at 21.5 MHz, about 1-2 MHz wide | A design item, **no part**. A fixed crystal filter does not fit R1 because the two channels sit 125 kHz apart with a fixed LO | not applicable (discrete LC) | not applicable | Low: R1's narrow selectivity relies entirely on the Si4732's 6 kHz filter. Bench: image at 78.5 MHz, whole-chain blocker response |
| Optional, default **unpopulated** | LNA footprint with bypass | Populate-on-demand for prototype 1 | | | Whether an LNA is needed rests on the receiver track's memory of ITU-R P.372 (unverified). Confidence low |
| LNA candidate | Qorvo SPF5043Z | 22.6 dB gain, 0.6 dB NF at 100 MHz and 25 mA at 3 V (receiver track's datasheet read); 46 mA is the 5 V IDQ. On 2 x AA alkaline it models 22.4-26.3 h at 3 V for LO 12-3 mA (`tools/power_budget.py`, normal audio, room temperature, not measured); the 5 V row of the script (16.7-18.7 h) overstates the 3.3 V case | DigiKey 'Active' ([DigiKey](https://www.digikey.com/en/products/detail/qorvo/SPF5043Z/2708620)); Qorvo page not readable (429) | 24,335 in stock, 27 wk, $5.60 @1 | The only LNA with datasheet figures at 100 MHz. Bench: current at 3.3 V, effect on overload from airband traffic |
| LNA candidate (unverified) | Mini-Circuits TSY-13LNB+ | 7.7 mA at 2.7 V, gain quoted only at 0.5 GHz (14.7 dB): **performance at 121 MHz UNVERIFIED** (datasheet 403). Needs a 2.5-2.9 V supply: an LDO that no track named or lifecycle-checked | DigiKey 'Active'; Mini-Circuits page 403 | 8,644 in stock, 16 wk, $4.26 @1 | Treat as an unverified bench footprint, not a design choice |
| Design item | RF preselector, at least 3 poles | needed because of the spurs below | no part | | Bench test with an ILS-frequency generator. Not measured and in no track |
| **FINAL**: clock | No TCXO | Calibrate the 100 MHz LO offset once per unit | | | 20 ppm of 100 MHz is 2.0 kHz against a +/-6 kHz ELT drift (secondary source) and the 6 kHz Si4732 filter. Option only for a Si5351C design: Jauch O 25,0-JT21ETE-A-K-3,3-LF (DigiKey 'Active', 1,969 in stock, 16 wk, $3.478 @10; clipped sine, 1.5 mA max, needs a squaring buffer); the Si5351A (10-MSOP) has no CLKIN |

**R1 frequency plan (arithmetic; the band-occupancy claims are UNVERIFIED).** LO 100 MHz, IF 21.5 / 21.375 MHz for channels 121.500 / 121.375 MHz, image 78.5 MHz (78.625 MHz for the second channel). Mixer spurs: 2x2 (2RF - 2LO = IF) at RF 110.75 / 110.6875 MHz, **inside the 108-112 MHz ILS localizer band** ([Wikipedia: Instrument landing system](https://en.wikipedia.org/wiki/Instrument_landing_system); the claim that this frequency carries an ILS channel rests on that band and the reviewer's memory of channel spacing: check an official ILS channel table); 3x3 at 107.17 MHz and 4x4 at 105.4 MHz, both near the FM broadcast band edge. The ADE-1L+ datasheet does not give the 2x2 / 3x3 spur suppression at 100 MHz LO (per the receiver track). The claim that a 21.5 MHz IF sits in the 13 m broadcast band is carried from the repo and has no source. Bench test: measure the 2x2 spur at RF 110.75 / 110.6875 MHz, 3x3 at 107.17 MHz, 4x4 at 105.4 MHz and the image at 78.5 MHz.

### 12.2 Fallback R3m (paper design, not for the batch board)

ADE-1L+, Si5351A-B-GTR LO at 142.9 MHz / 142.775 MHz (supradyne, IF 21.4 MHz, divide-by-6, VCO 857.4 MHz), ECS-96SMF21A15 crystal filter, an IF amplifier (**NO part selected**), and a log detector. Modelled 22.2-26.5 h on 2 x AA alkaline for an IF amplifier of 15-5 mA (`tools/power_budget.py`, normal audio, room temperature; the IF amp current is swept because no part is selected; not measured). Low confidence: the IF amplifier is unnamed, and the 1.5 kohm filter termination needs a matching network. Bench tests: Si5351 current with one output at 143 MHz (datasheet specifies output current only up to 100 MHz), Si5351 LO level into the ADE-1L+, the three half-IF spur frequencies (130.5, 132.2, 136.5 MHz high-side), adjacent-channel rejection of the 15 kHz filter (the ECS datasheet gives 18 dB at +/-25 kHz only).

| Role | Part | Lifecycle status | Stock / lead time / price ([DK] 2026-12-13, USD) | Notes |
|---|---|---|---|---|
| IF crystal filter | ECS-96SMF21A15 (21.4 MHz, 15 kHz, 2 dB, 2-pole, 1.5 kohm termination) | DigiKey 'Active' ([DigiKey](https://www.digikey.com/en/products/detail/ecs-inc/ECS-96SMF21A15/274089)); no manufacturer-side status exists on the ECS family page | 1,240 in stock, 24 wk, $4.82 @10 ($5.91 @1) | 21.4 MHz is the only IF with a verified in-stock crystal filter |
| IF filter (wider) | ECS-96SMF21A30 (30 kHz) | DigiKey 'Active' | 2,863 in stock, 27 wk, $3.988 @10 | |
| IF filter (second option) | ECS-10.7-15A with AD607ARSZ | DigiKey 'Active' (both); ADI status page unread, datasheet Rev C 2002 | ECS-10.7-15A 1,831 in stock, 25 wk, $1.082 @10; AD607ARSZ 1,758, 10 wk, $14.31 @10 | |
| LO synthesizer | Si5351A-B-GTR | DigiKey 'Active'; Skyworks pages 404 | **0 in stock**, 2,500 expected 22-Dec-2026, 8 wk, $1.826 @10 | 22 mA core. Rule: output up to 200 MHz, 150-200 MHz needs an integer divide-by-4 |
| Log detector | AD8310ARMZ-REEL7 | DigiKey 'Active'; ADI pages timed out: manufacturer status UNREAD | **0 in stock**, 1,000 expected 21-Jan-2027, 10 wk | Unconfirmed |
| Log detector (alternative) | AD8307ARZ | DigiKey 'Active'; ADI status unread | 1,214 in stock, 13 wk, $18.78 @10 | TME: not in the standard offer |

Not part of the final design: the R2 mixer SN74CB3Q3253 is dropped (S-to-A delay 1.5-6.7 ns against a 4.1 ns half-period at 121 MHz, control-input dynamic current 0.23 mA/MHz, about 28 mA at 121.5 MHz by the reviewer's arithmetic, and the Si5351 LO would sit 10 kHz from the beacon channel). The stock figure of 954 pieces quoted earlier belonged to the obsolete SN74CBT3253.
