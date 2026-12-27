# ESP32-C6 as the MCU (owner decision, 2026-12-27): evaluation

The owner chose the ESP32-C6 and ESP-IDF. This is the check the audit rule requires for a newly pulled-in part, run by a subagent. Prices and stock are DigiKey US snapshots read on 2026-12-27; some rows come from search-result
pages, not detail pages. Datasheet figures are second-hand (read by the agent). Nothing here is bench-measured.

Sources: C6 datasheet v1.6 https://www.espressif.com/sites/default/files/documentation/esp32-c6_datasheet_en.pdf ; MINI-1 datasheet v1.5 https://www.espressif.com/sites/default/files/documentation/esp32-c6-mini-1_mini-1u_datasheet_en.pdf ; errata v1.3 https://docs.espressif.com/projects/esp-chip-errata/en/latest/esp32c6/esp-chip-errata-en-master-esp32c6.pdf

## Parts, lifecycle and stock
| Part | DigiKey status | Stock | Lead | 1 pc | 10 / 25 pcs |
|---|---|---|---|---|---|
| ESP32-C6-MINI-1-N4 (PCB antenna, 4 MB, -40~85 C) | Active | 212 | 8 weeks | $4.53 | $3.92 / $3.71 |
| ESP32-C6-MINI-1-H4 (4 MB, -40~105 C) | Active | 955 | 8 weeks | $4.65 | $4.02 / $3.80 |
| ESP32-C6-MINI-1U-N4 / -H4 (u.FL) | Active | 403 / 584 | 8 weeks | $4.58 / $4.69 | $3.96 / $4.06 (10 pcs) |
| ESP32-C6-WROOM-1-N4 (backup, larger) | Active | 2,908 | 8 weeks | $5.10 | $4.41 / $4.17 |
| ESP32-C6-WROOM-1-N8 | Active, **0 stock** (650 past due, est. 21-Dec-2026) | 0 | 8 weeks | $5.55 | $4.80 / $4.54 |
| ESP32-C6-DevKitC-1-N8 (board) | Active | 588 | 12 weeks | $9.00 | not read |

- The MINI-1-H4, MINI-1U-N4 and WROOM-1-N8 rows come from a search page. MINI-1-H8 was not found; the -H8 and WROOM-1(U)-N16 variants were not read. Mouser, TME and LCSC were not readable (timeout, 403), so there is no second distributor and no JLCPCB library status.
- **Espressif lifecycle:** its product pages show no NRND or end-of-life text and no positive "mass production" text either. The longevity page says "ESP32-C6: At Least 12 Years" from 2023-01-01 (the "through 2035" arithmetic is the agent's, and Espressif reserves the right to change it).
- Modules are pre-certified (CE, FCC for the radio). Regulatory status of the assembled receive-only product is unresolved.
- **Recommendation:** prototype on the DevKitC-1-N8; batch on the MINI-1-N4 (or -H4 for the 105 C rating at about 3 % more), about 20 pieces; backup the WROOM-1-N4 (confirm its footprint first).

## Datasheet and errata findings
- **Board:** the owner's chip reads ESP32-C6FH4 (QFN32) revision v0.2, 4 MB embedded flash. ADC errata ADC-1477 is fixed in v0.2 (agent's read), so it does not affect this board. **CPU-863** (misaligned memory access may raise an exception) affects v0.0, v0.1 **and v0.2**, so firmware must avoid unaligned access (check packed structs and casts in `firmware/core`).
- **ADC:** 12-bit SAR, ADC1 only, up to 7 channels (MINI-1: IO0..IO6). DNL -8/+12 LSB, INL +-10 LSB, 100 kSPS max. Calibrated total error: +-12 mV (0-1000 mV and 0-1300 mV), +-23 mV (0-1900 mV), +-40 mV (0-3300 mV). Curve-fitting calibration exists in ESP-IDF; Espressif recommends a 100 nF bypass capacitor and multisampling.
  - Arithmetic, not measured: 1 LSB at the 3.3 V range is 0.81 mV, about 0.034 dB at the AD8310's 24 mV/dB. INL +-10 LSB is about +-0.34 dB; the +-40 mV total error is about +-1.7 dB absolute, mostly gain and offset that per-unit calibration can remove. A 95 dB detector spans about 2.3 V and fits the 3.3 V range.
- **No DAC.** The tone is an LEDC PWM square wave (6 channels) plus an RC filter.
- **Peripherals:** 2 I2C controllers (100 / 400 kbit/s, master), SPI2 mappable to any GPIO, 22 GPIOs on the MINI-1 (strapping pins GPIO8, GPIO9, GPIO15; IO12/13 are USB). The design needs about 14.
- **Supply:** the MINI-1 is 3.0-3.6 V (absolute max 3.6 V). **2 x AA cannot power it directly**; it needs the 3.3 V buck-boost.
- **Current, radio never started** (Table 5-10 modem-sleep, the nearest row): 80 MHz running 19 mA with peripheral clocks off, 30 mA on; 160 MHz running 27 / 38 mA. No datasheet row for "radio off".
- **No hardware FPU** (RV32IMAC). `float` and `std::exp` run in software; `double` should be avoided. At 160 MHz this should fit a 5-20 ms RSSI loop, but it is **unmeasured** (bench-plan F4).

## Radio off, and the RF risk
- ESP-IDF starts the radio only when Wi-Fi, Bluetooth or 802.15.4 is initialised; never calling them leaves it off. Make it structural: in the bring-up project (ESP-IDF v5.5.7) `CONFIG_BT_ENABLED` and `CONFIG_IEEE802154_ENABLED` can be set to n, but **`CONFIG_ESP_WIFI_ENABLED` stays y** whatever sdkconfig.defaults says. `idf_build_set_property(MINIMAL_BUILD ON)` in the project CMakeLists builds only what `main` requires: the resulting 57-component list contains no Wi-Fi, networking, PHY, coexistence or Bluetooth components (verified by building, 2026-12-27).
- **Not confirmed:** nothing from Espressif says the radio is "fully off". The 40 MHz crystal and the PLLs run regardless. **Arithmetic only:** the 3rd harmonic of 40 MHz is 120 MHz, **1.5 MHz below the 121.5 MHz channel**, and a 160 MHz CPU clock is 4 x 40 MHz. Clock spurs near the band are plausible and **unmeasured**. No community reports of C6 interference to a VHF receiver were found.
- **Precedent:** `ayumu-bekki/ardf_144_receiver` (ESP32-C6 on a Seeed XIAO board, Si5351 LO, NJM2594V mixer, 455 kHz IF filter, AGC-based S-meter; CERN-OHL-P-2.0). Its README gives no shielding, layout, ADC or measured results. Its ADC practice: ADC1, 12 dB attenuation, curve-fitting calibration, 10 samples averaged then an EMA. Its S-meter window is only about 155 mV. A commit mentions an ESP-IDF 6.0 change for an **I2C communication problem**: test the I2C driver against the Si5351 on v5.5.7.

## Decisions and bench tests
1. Power the module from the 3.3 V buck-boost, keep the radio unstarted and disabled in sdkconfig.
2. Place the module away from the RF can, and shield the RF section. Measure the receiver noise floor near 120, 121.5 and 160 MHz with the MCU held in reset versus running at 80 and 160 MHz.
3. ADC bench: step a generator through the AD8310/AD8307, plot code versus dB at 12 dB attenuation and at ATTEN2, compare raw versus calibrated, with and without the 100 nF capacitor and with 1/16/64-sample averaging, with the LCD, Si5351 and tone PWM running versus idle.
4. Log the rail current at 80 and 160 MHz; bursts above about 70 mA would mean a radio started.
5. Time the float core on the board; test the I2C driver with the Si5351 at 100 and 400 kHz.

Unknowns: Mouser/TME/LCSC data, a measured radio-off interference result, the toolchain version bundled with v5.5.7, and the regulatory status of the product.
