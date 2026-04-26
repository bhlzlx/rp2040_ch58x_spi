#pragma once

//#include <stdint.h>
#include <cstdint>
#include <string>
#include "hardware/spi.h"
 
// SPI Defines
// We are going to use SPI 0, and allocate it to the following GPIO pins
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define SPI_PORT spi0
#define PIN_MISO 16
#define PIN_CS   17
#define PIN_SCK  18
#define PIN_MOSI 19

// nRF24L01引脚定义
#define NRF24_CE_PIN   20
#define NRF24_IRQ_PIN  21

typedef struct  {
    // support 4 types of messages
    uint8_t msg_type : 2;
    // key states
    uint8_t up : 1; uint8_t down : 1; uint8_t left : 1; uint8_t right : 1; // 4
    uint8_t a : 1; uint8_t b : 1; uint8_t x : 1; uint8_t y : 1; // 4
    uint8_t lt : 1; uint8_t rt : 1; uint8_t lb : 1; uint8_t rb : 1; // 4
    uint8_t ls : 1; uint8_t rs : 1; // 2
    uint8_t start : 1; uint8_t back : 1; uint8_t select : 1; uint8_t home : 1; // 4
    // reserved bits
    uint8_t reserved : 4;
    uint8_t reserved2;
} rf24_key_state_t;


void initCH58xSPI(void);
bool readCH58xMsg(rf24_key_state_t* keyState);
