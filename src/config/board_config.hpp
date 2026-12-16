/**
 * @file board_config.hpp
 * @brief Board-specific hardware configuration
 * 
 * Author: Phaseshifted, IoT Developer. This is an Open Source project and provided without any liability or support.
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "pico/stdlib.h"

namespace Board {
    // Hardware version for payload header (1-byte)
    constexpr uint8_t HARDWARE_VERSION = 1;
    
    // LED configuration
    #if defined(PICO_DEFAULT_LED_PIN)
        constexpr uint LED_PIN = PICO_DEFAULT_LED_PIN;
    #else
        constexpr uint LED_PIN = 25; // Default for Pico
    #endif
    
    // GPIO pin assignments
    namespace GPIO {
        // SPI pins for TS-UNB module (SPI0)
        constexpr uint RADIO_SPI_SCK  = 18;  // SCK: GP18
        constexpr uint RADIO_SPI_MOSI = 19;  // TX: GP19
        constexpr uint RADIO_SPI_MISO = 16;  // RX: GP16
        constexpr uint RADIO_SPI_CS   = 17;  // CSn: GP17
        constexpr uint RADIO_RESET    = 22;  // GP22 for Reset pin
        
        // I2C pins for sensors
        // I2C0 interface
        constexpr uint I2C0_SDA = 4;  // GP4
        constexpr uint I2C0_SCL = 5;  // GP5
        
        // I2C1 interface
        constexpr uint I2C1_SDA = 6;  // GP6
        constexpr uint I2C1_SCL = 7;  // GP7
        
        // Power bank keep-alive GPIO
        constexpr uint POWERBANK_LOAD_PIN = 15;  // GP15 for dummy load
    }
    
    // Communication interfaces
    namespace Comm {
        // SPI interface for TS-UNB module
        #define RADIO_SPI_INTERFACE spi0
        constexpr uint RADIO_SPI_BAUDRATE = 4000000; // 4 MHz for TS-UNB RFM69HW
        
        // I2C interfaces
        #define I2C0_INTERFACE i2c0
        #define I2C1_INTERFACE i2c1
        constexpr uint I2C_BAUDRATE = 400000;  // 400 kHz
    }
    
    // Power management
    namespace Power {
        constexpr float BATTERY_LOW_VOLTAGE = 3.2f;
        constexpr float BATTERY_CRITICAL_VOLTAGE = 3.0f;
    }
}

/**
 * @brief Board configuration management class
 */
class BoardConfig {
public:
    BoardConfig();
    ~BoardConfig();
    
    /**
     * @brief Initialize board hardware
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Set status LED state
     * @param state true to turn on, false to turn off
     */
    void setStatusLED(bool state);
    
    /**
     * @brief Get status LED state
     * @return true if LED is on, false if off
     */
    bool getStatusLED() const;

private:
    bool m_initialized;
    bool m_led_state;
};
