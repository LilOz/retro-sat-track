#include "msp3525.hpp"

#include <Arduino.h>
#include <TFT_eSPI.h>

#include <initializer_list>

void initMsp3525(TFT_eSPI& display) {
    const auto writeRegister = [&display](uint8_t command,
                                          std::initializer_list<uint8_t> data = {}) {
        display.startWrite();
        display.writecommand(command);
        for (const auto byte : data) {
            display.writedata(byte);
        }
        display.endWrite();
    };

    // Let TFT_eSPI set up the bus, then reset before the panel vendor's sequence.
    display.init();
    digitalWrite(TFT_RST, LOW);
    delay(100);
    digitalWrite(TFT_RST, HIGH);
    delay(50);

    // LCDWIKI MSP3525/MSP3526 ST7796_Init.txt.
    writeRegister(0x11); // Sleep out
    delay(120);
    writeRegister(0x36, {0x48}); // Memory access control
    writeRegister(0x3A, {0x55}); // RGB565
    writeRegister(0xF0, {0xC3}); // Unlock extended commands
    writeRegister(0xF0, {0x96});
    writeRegister(0xB4, {0x01});
    writeRegister(0xB7, {0xC6});
    writeRegister(0xC0, {0xC0, 0x00});
    writeRegister(0xC1, {0x13});
    writeRegister(0xC2, {0xA7});
    writeRegister(0xC5, {0x21});
    writeRegister(0xE8, {0x40, 0x8A, 0x1B, 0x1B, 0x23, 0x0A, 0xAC, 0x33});
    writeRegister(0xE0, {0xD2, 0x05, 0x08, 0x06, 0x05, 0x02, 0x2A,
                         0x44, 0x46, 0x39, 0x15, 0x15, 0x2D, 0x32});
    writeRegister(0xE1, {0x96, 0x08, 0x0C, 0x09, 0x09, 0x25, 0x2E,
                         0x43, 0x42, 0x35, 0x11, 0x11, 0x28, 0x2E});
    writeRegister(0xF0, {0x3C}); // Lock extended commands
    writeRegister(0xF0, {0x69});
    delay(120);
    writeRegister(0x21); // Display inversion on
    writeRegister(0x29); // Display on
    display.setRotation(1);
}
