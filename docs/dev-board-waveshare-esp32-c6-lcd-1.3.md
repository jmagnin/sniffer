# Dev board: Waveshare ESP32-C6-LCD-1.3 (the owner's prototype board)

The pin map below is read from Waveshare's one-page schematic
https://files.waveshare.com/wiki/ESP32-C6-LCD-1.3/ESP32C6-1.3.pdf (dated 2026/3/30) and from the pin definitions in Waveshare's demo code
(https://files.waveshare.com/wiki/ESP32-C6-LCD-1.3/ESP32-C6-LCD-1.3_Demo.zip, `Display_ST7789.h`, `SD_Card.h`). Product page: https://docs.waveshare.com/ESP32-C6-LCD-1.3
(chip ESP32-C6FH4, 1.3-inch IPS 240 x 240 ST7789V2 over 4-wire SPI). The pin map is from the schematic and demo code, not tested; the bring-up firmware (`../firmware/README.md`) was flashed to the board on 2026-12-27 and boots, but its display, tone and channel switch are not yet confirmed by eye or ear.

## Pin map
| GPIO | Function on this board |
|---|---|
| 6 | SPI MOSI: LCD **and** microSD |
| 7 | SPI SCLK: LCD **and** microSD |
| 5 | SPI MISO: microSD only (the LCD does not use it) |
| 14 | LCD CS |
| 15 | LCD DC |
| 21 | LCD RESET |
| 22 | LCD backlight (through a MOSFET) |
| 4 | microSD CS |
| 8 | WS2812B RGB LED (also a strapping pin) |
| 9 | BOOT button (strapping pin; usable as a button after boot) |
| 12 / 13 | USB D- / D+ (the USB-Serial/JTAG port): do not use |
| 16 / 17 | UART0 TX / RX, broken out on the left header (free if the console is on USB) |
| **1, 2, 3** | **Header, free**: ADC1 channels 1-3 |
| **20, 23** | **Header, free** |

Headers (from the photo and the schematic): one 6-pin header with GND, 3V3, GPIO1, GPIO2, GPIO3 and 5V; one 6-pin header with GPIO23, 20, 17, 16, 13, 12.
GPIO0, 18 and 19 are not broken out.

## What this means for the sniffer
- **Only about 7 usable header GPIOs** (1, 2, 3, 20, 23 and, with the console on USB, 16 and 17), against about 14 needed by the full design (RSSI ADC, battery ADC, 2 x I2C, tone, 3 buttons, 2 channel-switch throws, attenuator control, PAM8302A shutdown, LNA bypass). The MINI-1 module has 22 GPIOs, so this is a limit of the dev board only.
- The bring-up project therefore tests a subset: RSSI ADC on GPIO1, battery ADC on GPIO2, I2C on GPIO23 (SDA) and GPIO20 (SCL) (the bring-up scan looks for a Si5351 at 0x60; the R1 receiver uses an Si4732 on the same bus), the tone on GPIO16 (UART0 TX, driven by the boot ROM at reset, harmless on an output), the channel-switch throws on GPIO17 (UART0 RX, an input at boot) and GPIO3, and the BOOT button (GPIO9) as MARK. **Do not wire a switch contact to GPIO16**: it is driven during boot. Attenuator control would need an I2C expander on the same bus.
- **The LCD panel uses the SPI bus the microSD shares.** The onboard TFT is a colour IPS TFT, good for building the UI, but it is not the sunlight-readable memory LCD in the product design; the display choice for the final unit is an open owner question.
- **The LCD is mounted on the board** (owner, 2026-12-27). The schematic shows a 12-pin FPC connector for the panel (GND, LEDK, LEDA, VDD, GND, GND, D/C, CS, SCL, SDA, RES, GND).
