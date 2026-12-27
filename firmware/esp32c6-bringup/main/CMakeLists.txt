# SPDX-License-Identifier: MIT
idf_component_register(SRCS "main.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES sniffer_core esp_driver_gpio esp_driver_ledc esp_driver_i2c
                                esp_driver_spi esp_adc esp_lcd esp_timer esp_hw_support)
