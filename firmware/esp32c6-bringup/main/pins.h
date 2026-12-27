// SPDX-License-Identifier: MIT
// Pin map for the Waveshare ESP32-C6-LCD-1.3 dev board, from its schematic and demo code
// (see docs/dev-board-waveshare-esp32-c6-lcd-1.3.md). Not yet verified on hardware.
#pragma once
#include "driver/gpio.h"

// ST7789 LCD (SPI2). MISO is shared with the microSD slot and unused by the LCD.
constexpr gpio_num_t kLcdMosi = GPIO_NUM_6;
constexpr gpio_num_t kLcdSclk = GPIO_NUM_7;
constexpr gpio_num_t kLcdCs   = GPIO_NUM_14;
constexpr gpio_num_t kLcdDc   = GPIO_NUM_15;
constexpr gpio_num_t kLcdRst  = GPIO_NUM_21;
constexpr gpio_num_t kLcdBl   = GPIO_NUM_22;
constexpr int kLcdWidth = 240;
constexpr int kLcdHeight = 240;

// Free header pins used for the bring-up tests.
constexpr gpio_num_t kRssiAdcPin = GPIO_NUM_1;   // ADC1 channel 1: analog test input (R1 reads RSSI from the Si4732 over I2C; a log detector would use this in R3m)
constexpr gpio_num_t kBatAdcPin  = GPIO_NUM_2;   // ADC1 channel 2: battery divider
constexpr gpio_num_t kTonePin    = GPIO_NUM_16;  // LEDC square wave to an RC filter / amplifier (UART0 TX: the boot ROM
                                                 // may chirp on it at reset, which is harmless on an output)
constexpr gpio_num_t kI2cSda     = GPIO_NUM_23;  // I2C: the Si4732 in R1 (the Si5351 only in the R3m fallback)
constexpr gpio_num_t kI2cScl     = GPIO_NUM_20;
constexpr gpio_num_t kSwitchReal = GPIO_NUM_17;  // SPDT channel switch, throw A (REAL), to GND when closed (UART0 RX: an input at boot)
constexpr gpio_num_t kSwitchExer = GPIO_NUM_3;   // throw B (EXERCISE). Never wire a switch to GPIO16 (UART0 TX is driven during boot)
constexpr gpio_num_t kMarkButton = GPIO_NUM_9;   // onboard BOOT button, active low (strapping pin)
