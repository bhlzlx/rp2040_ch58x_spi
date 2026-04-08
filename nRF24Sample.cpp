#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/pio.h"
#include "hardware/uart.h"
#include <stdlib.h>
#include <string.h>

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

// nRF24L01配置
#define NRF24_CHANNEL     100  // 2.408 GHz
#define NRF24_PAYLOAD_SIZE 4 + 4 // RSSI + packet size

#include "nRF24L01.h"

// nRF24L01实例
nrf24l01_t nrf24;

#include "blink.pio.h"
#include "nRF24L01.h"

void blink_pin_forever(PIO pio, uint sm, uint offset, uint pin, uint freq) {
    blink_program_init(pio, sm, offset, pin);
    pio_sm_set_enabled(pio, sm, true);

    printf("Blinking pin %d at %d Hz\n", pin, freq);

    // PIO counter program takes 3 more cycles in total than we pass as
    // input (wait for n + 1; mov; jmp)
    pio->txf[sm] = (125000000 / (2 * freq)) - 3;
}

// UART defines
// By default the stdout UART is `uart0`, so we will use the second one
#define UART_ID uart1
#define BAUD_RATE 115200

// Use pins 4 and 5 for UART1
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define UART_TX_PIN 4
#define UART_RX_PIN 5


typedef struct  {
    // 四种消息类型
    uint8_t msg_type : 2;
    // 按键状态
    uint8_t up : 1; uint8_t down : 1; uint8_t left : 1; uint8_t right : 1; // 4
    uint8_t a : 1; uint8_t b : 1; uint8_t x : 1; uint8_t y : 1; // 4
    uint8_t lt : 1; uint8_t rt : 1; uint8_t lb : 1; uint8_t rb : 1; // 4
    uint8_t ls : 1; uint8_t rs : 1; // 2
    uint8_t start : 1; uint8_t back : 1; uint8_t select : 1; uint8_t guide : 1; // 4
    // 上边有20个位了
    uint8_t reserved : 4;
} key_state_t;

static const uint8_t reverse_bits_table[256] = {
        0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0, 0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0,
        0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8, 0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8,
        0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4, 0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4,
        0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC, 0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC,
        0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2, 0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2,
        0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA, 0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
        0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6, 0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6,
        0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE, 0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
        0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1, 0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
        0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9, 0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9,
        0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5, 0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
        0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED, 0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
        0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3, 0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3,
        0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB, 0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
        0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7, 0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7,
        0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF, 0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF
    };

const uint8_t crc8_table[256] = {
    0x00, 0x07, 0x0E, 0x09, 0x1C, 0x1B, 0x12, 0x15, 0x38, 0x3F, 0x36, 0x31, 0x24, 0x23, 0x2A, 0x2D,
    0x70, 0x77, 0x7E, 0x79, 0x6C, 0x6B, 0x62, 0x65, 0x48, 0x4F, 0x46, 0x41, 0x54, 0x53, 0x5A, 0x5D,
    0xE0, 0xE7, 0xEE, 0xE9, 0xFC, 0xFB, 0xF2, 0xF5, 0xD8, 0xDF, 0xD6, 0xD1, 0xC4, 0xC3, 0xCA, 0xCD,
    0x90, 0x97, 0x9E, 0x99, 0x8C, 0x8B, 0x82, 0x85, 0xA8, 0xAF, 0xA6, 0xA1, 0xB4, 0xB3, 0xBA, 0xBD,
    0xC7, 0xC0, 0xC9, 0xCE, 0xDB, 0xDC, 0xD5, 0xD2, 0xFF, 0xF8, 0xF1, 0xF6, 0xE3, 0xE4, 0xED, 0xEA,
    0xB7, 0xB0, 0xB9, 0xBE, 0xAB, 0xAC, 0xA5, 0xA2, 0x8F, 0x88, 0x81, 0x86, 0x93, 0x94, 0x9D, 0x9A,
    0x27, 0x20, 0x29, 0x2E, 0x3B, 0x3C, 0x35, 0x32, 0x1F, 0x18, 0x11, 0x16, 0x03, 0x04, 0x0D, 0x0A,
    0x57, 0x50, 0x59, 0x5E, 0x4B, 0x4C, 0x45, 0x42, 0x6F, 0x68, 0x61, 0x66, 0x73, 0x74, 0x7D, 0x7A,
    0x89, 0x8E, 0x87, 0x80, 0x95, 0x92, 0x9B, 0x9C, 0xB1, 0xB6, 0xBF, 0xB8, 0xAD, 0xAA, 0xA3, 0xA4,
    0xF9, 0xFE, 0xF7, 0xF0, 0xE5, 0xE2, 0xEB, 0xEC, 0xC1, 0xC6, 0xCF, 0xC8, 0xDD, 0xDA, 0xD3, 0xD4,
    0x69, 0x6E, 0x67, 0x60, 0x75, 0x72, 0x7B, 0x7C, 0x51, 0x56, 0x5F, 0x58, 0x4D, 0x4A, 0x43, 0x44,
    0x19, 0x1E, 0x17, 0x10, 0x05, 0x02, 0x0B, 0x0C, 0x21, 0x26, 0x2F, 0x28, 0x3D, 0x3A, 0x33, 0x34,
    0x4E, 0x49, 0x40, 0x47, 0x52, 0x55, 0x5C, 0x5B, 0x76, 0x71, 0x78, 0x7F, 0x6A, 0x6D, 0x64, 0x63,
    0x3E, 0x39, 0x30, 0x37, 0x22, 0x25, 0x2C, 0x2B, 0x06, 0x01, 0x08, 0x0F, 0x1A, 0x1D, 0x14, 0x13,
    0xAE, 0xA9, 0xA0, 0xA7, 0xB2, 0xB5, 0xBC, 0xBB, 0x96, 0x91, 0x98, 0x9F, 0x8A, 0x8D, 0x84, 0x83,
    0xDE, 0xD9, 0xD0, 0xD7, 0xC2, 0xC5, 0xCC, 0xCB, 0xE6, 0xE1, 0xE8, 0xEF, 0xFA, 0xFD, 0xF4, 0xF3
};

uint8_t Get_CRC8(uint8_t *ptr, uint8_t len) {
    uint8_t crc = 0x00;
    while(len--) {
        crc = crc8_table[crc ^ *ptr++];
    }
    return crc;
}

bool checkCRC(uint8_t *ptr, uint8_t len, uint8_t crc) {
    uint8_t rst = Get_CRC8(ptr, len);
    return rst == crc;
}

struct msg_unwrapper {
    union {
        uint8_t data[3];
        key_state_t key_state;
    };
};


uint32_t packet_count = 0;

// 正确率验证统计变量
uint32_t total_packets_received = 0;
uint32_t valid_packets = 0;
uint32_t invalid_packets = 0;
uint32_t crc_errors = 0;
uint32_t last_status_print = 0;
uint32_t last_packet_time = 0;
float success_rate = 0.0f;
float error_rate = 0.0f;

msg_unwrapper msg;

void handle_payload(uint8_t *buf) {
    memcpy(&msg, buf, sizeof(msg));
    printf("Received: %02x %02x %02x %02x\n", msg.data[0], msg.data[1], msg.data[2], msg.key_state.reserved);
    // 位反转处理
    for(int i = 0; i < NRF24_PAYLOAD_SIZE; i++) {
        buf[i] = reverse_bits_table[buf[i]];
    }
    uint8_t rssi =  buf[0];
    uint8_t packet_size =  buf[1];
    msg.data[0] = buf[2];
    msg.data[1] = buf[3];
    msg.data[2] = buf[4];
    
    // CRC校验
    bool valid = checkCRC(buf + 2, 3, buf[5]);
    
    if(valid) {
        printf("CRC check pass\n");
        valid_packets++;
    }
    else {
        printf("CRC check fail\n");
        invalid_packets++;
    }
    total_packets_received++;
}

int main()
{
    stdio_init_all();

    // // SPI initialisation. This example will use SPI at 1MHz.
    // spi_init(SPI_PORT, 1000*1000);
    // gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    // gpio_set_function(PIN_CS,   GPIO_FUNC_SIO);
    // gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    // gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    
    // // Chip select is active-low, so we'll initialise it to a driven-high state
    // gpio_set_dir(PIN_CS, GPIO_OUT);
    // gpio_put(PIN_CS, 1);
    // For more examples of SPI use see https://github.com/raspberrypi/pico-examples/tree/master/spi

    // PIO Blinking example
    PIO pio = pio0;
    uint offset = pio_add_program(pio, &blink_program);
    printf("Loaded program at %d\n", offset);
    
    #ifdef PICO_DEFAULT_LED_PIN
    blink_pin_forever(pio, 0, offset, PICO_DEFAULT_LED_PIN, 3);
    #else
    blink_pin_forever(pio, 0, offset, 6, 3);
    #endif
    // For more pio examples see https://github.com/raspberrypi/pico-examples/tree/master/pio

    spi_init(SPI_PORT, 1000*1000);
    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_CS,   GPIO_FUNC_SIO);
    gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    
    // Chip select is active-low, so we'll initialise it to a driven-high state
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_put(PIN_CS, 1);

    // Set up our UART
    uart_init(UART_ID, BAUD_RATE);
    // Set the TX and RX pins by using the function select on the GPIO
    // Set datasheet for more information on function select
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);
    
    // Use some the various UART functions to send out data
    // In a default system, printf will also output via the default UART
    
    // Send out a string, with CR/LF conversions
    uart_puts(UART_ID, " Hello, UART!\n");
    
    // For more examples of UART use see https://github.com/raspberrypi/pico-examples/tree/master/uart

    // 初始化nRF24L01
    printf("Initializing nRF24L01...\n");
    nrf24_init(&nrf24, SPI_PORT, PIN_CS, NRF24_CE_PIN, NRF24_IRQ_PIN);
    nrf24_config(&nrf24, NRF24_CHANNEL, NRF24_PAYLOAD_SIZE);

    

    uint8_t rf_setup = nrf24_read_register(&nrf24, NRF24_REG_RF_SETUP);
    printf("RF_SETUP: %02x\n", rf_setup);
    // uint8_t rate_get = nrf24_get_data_rate(&nrf24);
    // printf("Current channel: %d\n", channel_get);
    // printf("Current data rate: %d\n", rate_get);
    printf("nRF24L01 initialized successfully!\n");
    printf("Listening on channel %d\n", NRF24_CHANNEL);

    uint8_t rx_buffer[NRF24_PAYLOAD_SIZE];
    uint32_t baudrate = spi_get_baudrate(SPI_PORT);
    printf("SPI baudrate: %d\n", baudrate);

    uint8_t addr_width = nrf24_read_register(&nrf24, NRF24_REG_SETUP_AW);

    printf("Address width: %d\n", addr_width);

    while (true) {
        // 检查是否有数据
        if (nrf24_data_available(&nrf24)) {
            
            memset(rx_buffer, 0, NRF24_PAYLOAD_SIZE);
            // 读取数据
            nrf24_read_payload(&nrf24, NRF24_PAYLOAD_SIZE, handle_payload);
            // 更新最后接收时间
            last_packet_time = to_ms_since_boot(get_absolute_time());
        }
        
        // 每5秒打印一次通信质量报告
        uint32_t current_time = to_ms_since_boot(get_absolute_time());
        if (current_time - last_status_print > 5000) {
            // 计算正确率和错误率
            if (total_packets_received > 0) {
                success_rate = (float)valid_packets / total_packets_received * 100.0f;
                error_rate = (float)invalid_packets / total_packets_received * 100.0f;
            }
            
            // 检查通信中断
            uint32_t time_since_last_packet = current_time - last_packet_time;
            bool communication_lost = (time_since_last_packet > 10000); // 10秒无数据
            
            printf("\n📊 === 通信质量报告 ===\n");
            printf("📈 统计时段: 5秒\n");
            printf("📦 总接收包数: %lu\n", total_packets_received);
            printf("✅ 有效数据包: %lu\n", valid_packets);
            printf("❌ 无效数据包: %lu\n", invalid_packets);
            printf("🔍 CRC错误数: %lu\n", crc_errors);
            printf("🎯 正确率: %.2f%%\n", success_rate);
            printf("⚠️  错误率: %.2f%%\n", error_rate);
            printf("⏰ 距最后数据包: %lums\n", time_since_last_packet);
            
            // 通信质量评级
            printf("📋 质量评级: ");
            if (success_rate >= 99.0f) {
                printf("💎 优秀 (≥99%%) \n");
            } else if (success_rate >= 95.0f) {
                printf("✅ 良好 (95-99%%) \n");
            } else if (success_rate >= 80.0f) {
                printf("⚠️  一般 (80-95%%) \n");
            } else {
                printf("❌ 较差 (<80%%) \n");
            }
            
            // 实时性能评估
            printf("⚡ 实时性能: ");
            if (total_packets_received >= 50) {
                printf("🔥 高流量\n");
            } else if (total_packets_received >= 10) {
                printf("📊 中等流量\n");
            } else if (total_packets_received > 0) {
                printf("📉 低流量\n");
            } else {
                printf("🔇 无数据\n");
            }
            
            if (communication_lost) {
                printf("🚨 通信中断警告: 超过10秒未收到数据\n");
            }
            
            printf("======================\n\n");
            
            // 重置统计（保持5秒窗口统计）
            total_packets_received = 0;
            valid_packets = 0;
            invalid_packets = 0;
            crc_errors = 0;
            
            last_status_print = current_time;
        }
        
        sleep_ms(1);  // 短暂延迟，避免过度占用CPU
    }
}