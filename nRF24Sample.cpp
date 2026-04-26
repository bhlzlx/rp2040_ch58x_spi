#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/pio.h"
#include "hardware/uart.h"
#include <stdlib.h>
#include <string.h>
#include "ch58x_spi.h"



#include "blink.pio.h"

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


int main()
{
    stdio_init_all();

    // // Chip select is active-low, so we'll initialise it to a driven-high state
    // gpio_set_dir(PIN_CS, GPIO_OUT);z`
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

    initCH58xSPI();

    rf24_key_state_t msg;

    while(true) {
        bool ret = readCH58xMsg(&msg);
        if(ret) {
            printf("ret: %d, msg: %d\n", msg.up, msg.lb);
        }
        sleep_ms(1);
    }

    // // 初始化nRF24L01
    // printf("Initializing nRF24L01...\n");
    // nrf24_init(&nrf24, SPI_PORT, PIN_CS, NRF24_CE_PIN, NRF24_IRQ_PIN);
    // nrf24_config(&nrf24, NRF24_CHANNEL, NRF24_PAYLOAD_SIZE);

    

    // uint8_t rf_setup = nrf24_read_register(&nrf24, NRF24_REG_RF_SETUP);
    // printf("RF_SETUP: %02x\n", rf_setup);
    // // uint8_t rate_get = nrf24_get_data_rate(&nrf24);
    // // printf("Current channel: %d\n", channel_get);
    // // printf("Current data rate: %d\n", rate_get);
    // printf("nRF24L01 initialized successfully!\n");
    // printf("Listening on channel %d\n", NRF24_CHANNEL);

    // uint8_t rx_buffer[NRF24_PAYLOAD_SIZE];
    // uint32_t baudrate = spi_get_baudrate(SPI_PORT);
    // printf("SPI baudrate: %d\n", baudrate);

    // uint8_t addr_width = nrf24_read_register(&nrf24, NRF24_REG_SETUP_AW);

    // printf("Address width: %d\n", addr_width);

    // while (true) {
    //     // 检查是否有数据
    //     if (nrf24_data_available(&nrf24)) {
            
    //         memset(rx_buffer, 0, NRF24_PAYLOAD_SIZE);
    //         // 读取数据
    //         nrf24_read_payload(&nrf24, NRF24_PAYLOAD_SIZE, handle_payload);
    //         // 更新最后接收时间
    //         last_packet_time = to_ms_since_boot(get_absolute_time());
    //     }
        
    //     // 每5秒打印一次通信质量报告
    //     uint32_t current_time = to_ms_since_boot(get_absolute_time());
    //     if (current_time - last_status_print > 5000) {
    //         // 计算正确率和错误率
    //         if (total_packets_received > 0) {
    //             success_rate = (float)valid_packets / total_packets_received * 100.0f;
    //             error_rate = (float)invalid_packets / total_packets_received * 100.0f;
    //         }
            
    //         // 检查通信中断
    //         uint32_t time_since_last_packet = current_time - last_packet_time;
    //         bool communication_lost = (time_since_last_packet > 10000); // 10秒无数据
            
    //         printf("\n📊 === 通信质量报告 ===\n");
    //         printf("📈 统计时段: 5秒\n");
    //         printf("📦 总接收包数: %lu\n", total_packets_received);
    //         printf("✅ 有效数据包: %lu\n", valid_packets);
    //         printf("❌ 无效数据包: %lu\n", invalid_packets);
    //         printf("🔍 CRC错误数: %lu\n", crc_errors);
    //         printf("🎯 正确率: %.2f%%\n", success_rate);
    //         printf("⚠️  错误率: %.2f%%\n", error_rate);
    //         printf("⏰ 距最后数据包: %lums\n", time_since_last_packet);
            
    //         // 通信质量评级
    //         printf("📋 质量评级: ");
    //         if (success_rate >= 99.0f) {
    //             printf("💎 优秀 (≥99%%) \n");
    //         } else if (success_rate >= 95.0f) {
    //             printf("✅ 良好 (95-99%%) \n");
    //         } else if (success_rate >= 80.0f) {
    //             printf("⚠️  一般 (80-95%%) \n");
    //         } else {
    //             printf("❌ 较差 (<80%%) \n");
    //         }
            
    //         // 实时性能评估
    //         printf("⚡ 实时性能: ");
    //         if (total_packets_received >= 50) {
    //             printf("🔥 高流量\n");
    //         } else if (total_packets_received >= 10) {
    //             printf("📊 中等流量\n");
    //         } else if (total_packets_received > 0) {
    //             printf("📉 低流量\n");
    //         } else {
    //             printf("🔇 无数据\n");
    //         }
            
    //         if (communication_lost) {
    //             printf("🚨 通信中断警告: 超过10秒未收到数据\n");
    //         }
            
    //         printf("======================\n\n");
            
    //         // 重置统计（保持5秒窗口统计）
    //         total_packets_received = 0;
    //         valid_packets = 0;
    //         invalid_packets = 0;
    //         crc_errors = 0;
            
    //         last_status_print = current_time;
    //     }
        
    //     sleep_ms(1);  // 短暂延迟，避免过度占用CPU
    // }
}