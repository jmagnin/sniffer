# Changelog

Decisions that replaced earlier ones, newest first. The docs describe only the current design; this file is the only place the old choices are recorded.

## 2026-12-27
- **Sourcing:** all parts from China (LCSC / JLCPCB, Shenzhen panel makers). `docs/bom-china.md` is the purchasing list. Consequences: the Newhaven panel and GCT USB-C receptacle are replaced (new footprints), the 100 MHz LO becomes an MSTM output-enable part, the ADE-1L+ mixer has 2 pieces in stock, and no China source was verified for the protected 18650 cell, the waterproof speaker, the vent plug or the BNC cap.
- **Display:** colour TFT required for the product (the monochrome Sharp memory LCD and its connector are dropped); the banner shows 121.5 (orange, real) or 121.375 (green hatched, exercise) and the attenuator step is an integer column right of the bar. Baseline panel Newhaven NHD-1.5-240240AF-CSXP; the power model now uses its 100 mA backlight (about 13-15 h instead of 23-33 h; still well above the 4-5 h requirement).
- **Docs cleanup:** removed the superseded analyses (AA/AAA/lithium-primary cells, R2 chain, STM32/RP2040/nRF MCUs, SA615-class superhet, the PGA103/LM386 "R3 as written", the reassessment and lifecycle-audit narratives). Reference files renamed: `docs/research/*` -> `docs/receiver.md`, `docs/firmware-ux.md`, `docs/reference-design.md`, `docs/bom.md`.
- **USB port** added: data-only USB-C inside the battery compartment to load and flash firmware (replaces "no port").
- **Battery:** one protected Li-ion 18650, charged at home in an external charger (replaces 2 x AA; also dropped: on-board charger, USB-C charging, gauge, cold-charge inhibit).
- **MCU: ESP32-C6 with ESP-IDF v5.5.7** (replaces STM32U073/U031 and PlatformIO; the STM32U083 was unbuyable: 0 stock, 52 weeks).
- **Requirement: 4-5 h of consecutive sniffing** (replaces the 24 h proposal and the battery-first priority). The LNA is no longer left off for power reasons.
- **Power model** now uses the ESP32-C6's real 30-38 mA (the earlier model assumed an STM32 at 0.4 mA).

## 2026-12-13
- **Receiver:** R1 (ADE-1L+ down-converter, fixed 100 MHz LO, Si4732) stays primary. **Dropped:** the discrete R2 chain (the SN74CBT3253 mixer is obsolete and the SN74CB3Q3253 cannot switch at 121 MHz), the SA615/SA605/SA612 superhet (discontinued), Si4464, BK4819 and other receiver options. The collaborator's superhet survives only as the paper fallback R3m (ADE-1L+, Si5351 LO with LO = RF + IF, 21.4 MHz crystal filter, log detector); its PGA103, LM386 and ESP32-C6-as-low-power choices were rejected on datasheet facts.
- **Parts replaced after the lifecycle audit:** NKK M2012SS1W01 switch (obsolete), BAP64 PIN diodes (obsolete), STM32L412 as a fallback (0 stock), CMS0201KLX speaker (0 stock).
- **Scope:** 121.500 and 121.375 MHz (two channels, obvious switch and indicator). 406 and 243 MHz are out.
- **Project:** name YotasaweSniffer, MIT licence, parts may come from China.
