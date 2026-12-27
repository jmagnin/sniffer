# Reference design: VK3YNG Foxhunt Sniffer

YotasaweSniffer is an independent implementation of the concept of the VK3YNG Sniffer (auto-ranging attenuator, pitch-coded signal strength). We read the public manual and cite its antenna dimensions. We copied no firmware, schematic, layout, text or name. It is **not** a clean-room design, because the manual was read (the firmware README states the same).

Legend: **[read]** the text or PDF was read on 2026-12-27 and the number below is quoted from it; **[carried]** read in an earlier session and not re-read; **[U]** unverified.

## Sources
| ID | Source | URL |
|---|---|---|
| S1 | Author's site (MK4 shown as out of stock) | http://www.foxhunt.com.au/ |
| S2 | MK4 manual page, HTML, with hardware and firmware revision history | http://www.foxhunt.com.au/2m_sniffer/manual.htm |
| S3 | MK4 manual V4.2 PDF, 18 pages, (c) 2020 Bryan Ackerly, VK3YNG | http://www.foxhunt.com.au/2m_sniffer/manual_V4_2.pdf |
| S4 | MK3 / MK4 / MicroSniffer comparison table | http://www.foxhunt.com.au/microsniffer/vk3yng_sniffer_comparison_table.html |
| S5 | Author's other projects | http://www.foxhunt.com.au/other_foxhunt_projects/other_foxhunt_projects.html |
| S6 | Reseller page (availability not re-checked) | https://www.rdfantennas.com/products/mk4-sniffer/ |

## What it is
A commercial, closed-source handheld by Bryan Ackerly, VK3YNG: a synthesised, dual-conversion superheterodyne receiver with an automatic attenuator and an audible signal-strength tone, used with an external directional antenna (ARDF, general foxhunting, Civil Air Patrol use) (S3 p.3). It is a single-antenna amplitude (RSSI) homing tool: the operator sweeps a Yagi and listens for the pitch peak. It is not Doppler and not a phase interferometer.

## Hardware facts we rely on (MK4, hardware V4.2)
| Item | Finding | Source |
|---|---|---|
| Receiver | Synthesised (PLL + VCO) dual-conversion superhet, 120-150 MHz front end; block diagram shows a 10.7 MHz first IF and 455 kHz second IF | S4; S3 p.18 [read] |
| Coverage | 120-122.995 MHz and 143-149.995 MHz in 5 kHz steps (special builds differ) | S3 p.12, p.18 [read] |
| 121.5 MHz | Factory memory 5, tone mode. The manual says the unit "can be used to locate the homing frequency of PLB, ELT and EPIRB emergency beacons" with an appropriate antenna | S3 p.12 [read] |
| Modes | AM, FM, signal-strength tone | S3 p.18 [read] |
| Channel bandwidth | 16 kHz | S3 p.18 [read] |
| Sensitivity | Better than -120 dBm | S3 p.18 [read] |
| Attenuator | Automatic, steps of approximately 15 dB each time a signal-strength threshold is reached; the display shows the step count, 0 = maximum sensitivity, 9 = about 135 dB. Attenuator technology not stated | S3 p.3 [read]; S4 (9 ranges, 15 dB/step) [read] |
| Signal strength | Audible tone whose pitch rises with level, chosen because the ear is more sensitive to pitch than to loudness; a software algorithm avoids "compression" at high levels. Maximum tone frequency programmable 2 kHz or 8 kHz | S3 p.3, p.18 [read] |
| Front end | V4.2: Qorvo SPF5043Z LNA (V4.1 and earlier: NXP BF1212WR). IF 45.1 MHz in V4.1 and V4.2; IF chip AKM AK2365A (the S3 p.18 block diagram still shows 10.7 MHz / 455 kHz) | S2 [read] |
| Display | 7-segment LED showing the range digit; 13-key water-resistant keypad | S4 [read] |
| Audio | 27 mm internal speaker, 3.5 mm stereo headphone jack | S4 [read]; S3 p.18 [read] |
| Antenna | BNC | S3 p.18 [read] |
| Power | 2 x AA alkaline or lithium (3 V). Rechargeable Li-ion "MUST NOT be used" (terminal voltage); NiMH works but is discouraged | S3 p.16 [read] |
| Size | 76 x 80 x 25 mm without BNC | S3 p.18 [read] |

### Where the sources disagree
- Maximum input level: +26 dBm (S3 p.18, read), +24 dBm (S4, read), "greater than +30 dBm" (S2, read).
- Battery life on alkaline: "3+ hours" (S3 p.18 and S4, read), "typically 8+ hours" (S2, read).
- IF frequency: the S3 p.18 block diagram (10.7 MHz / 455 kHz) against S2's 45.1 MHz for V4.1 and V4.2. We rely on none of these figures.
- Not found: price (S1 asks for a quote by email), attenuator technology, and any schematic.

## Measurement method and UI that we reuse as concepts
- **Auto-ranging:** ranging up is automatic with minimal delay; ranging down is delayed so the operator can sweep without the range falling. The delay is 1 to 5 s (factory default 2 s), and a delay of zero disables down-ranging and gives a "peak hold" mode in which the range button resets the held range (S3 p.9 [read]). The range digit is the coarse distance indicator, the pitch the fine one.
- **Pitch-coded tone** for eyes-free use (S3 p.3).
- **Auto power-off** after 10 minutes with no key press or no upward range progression (S3 p.4 [read]).
- Other features we do not use: keypad frequency entry and memories, ARDF timer mode, Morse announcements, low-tone mode, tone filter levels and "peak extend" (S2, S3).

Our own design differs: two fixed channels selected by a switch, a graphic display with a persistent channel banner, three buttons, and a different receiver (see `receiver.md`). Our auto-range numbers are placeholders defined in `firmware-ux.md`, not the VK3YNG values.

## Antenna dimensions we cite
S3 p.17 [read], "Typical 3-element Beam Antenna (based on VK3VT design)", element material 10 mm aluminium tubing, element lengths tip to tip, all in millimetres:

| Quantity | 121 MHz | 146 MHz |
|---|---|---|
| Reflector | 1237 | 1029 |
| Driven element | 1178 | 981 |
| Director | 1118 | 930 |
| Element spacing | 373 | 311 |
| Tap length (typical, may need adjustment) | 138 | 115 |
| Balun length (RG174 coax) | 815 | 680 |

The manual text says three elements are a good compromise for portable use and that the design is "largely a matter of personal choice". It shows a sniffer mounting plate of 73 x 80 mm. **Boom length is not stated.** The "about 0.75 m" used in our docs is arithmetic (2 x 373 mm = 746 mm). The coax, BNC plug and balun details for our unit are not specified; a built antenna must be tuned and its SWR measured.

## Licence status and what we may reuse
- **Source code:** not published. **Schematics:** not published (only a block diagram, S3 p.18, and the revision history in S2). The MK3 page title mentions a schematic; we did not open it (S5) [carried].
- **Licence:** none stated in anything read. The manual carries "(c) 2020, Bryan Ackerly, VK3YNG" on every page, so default copyright applies. This is a general principle, not legal advice and not an author statement.
- **We may:** build an independent receiver with the same concept (auto-ranging attenuator, pitch-coded RSSI tone), and cite the public manual for the antenna starting dimensions.
- **We may not:** copy firmware, PCB layout, manual text, graphics or the VK3YNG name and branding. Patent status of the concept is unverified.
- **For anything closer than a concept-level independent implementation,** ask the author (info@foxhunt.com.au, S3 p.18 [read]).
- The author's other projects state no licence or source either (S5) [carried].
- **Open owner question:** the name "YotasaweSniffer" borrows the word "Sniffer" from the VK3YNG product name.
- No open-source clone of the VK3YNG unit was found.

## Precedent: ayumu-bekki/ardf_144_receiver
https://github.com/ayumu-bekki/ardf_144_receiver, licence CERN-OHL-P-2.0 (GitHub metadata) [carried]. An ESP32-C6 (Seeed XIAO board) + Si5351 LO 144 MHz ARDF receiver with KiCad PCB, ESP-IDF C++ firmware, case and Yagi design (README in Japanese). It is the precedent for an ESP32-C6 driving a VHF receiver. It is 144 MHz only, so its RF front end does not carry over. Our project is MIT-licensed; this design is a reference only. Its ESP32-C6 practice and the lessons we record (ADC1 with curve-fitting calibration and averaging, a narrow S-meter window of about 155 mV, an I2C issue mentioned in a commit for ESP-IDF 6.0, and no published shielding, layout or measurements) are in `esp32c6-evaluation.md`.
