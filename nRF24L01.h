#ifndef NRF24L01_H
#define NRF24L01_H
#ifdef __cplusplus
extern "C" {
#endif
 
#include <stdint.h>
#include <stdbool.h>
#include "hardware/spi.h"
 
// nRF24L01寄存器地址
#define NRF24_REG_CONFIG      0x00
#define NRF24_REG_EN_AA       0x01
#define NRF24_REG_EN_RXADDR   0x02
#define NRF24_REG_SETUP_AW    0x03
#define NRF24_REG_SETUP_RETR  0x04
#define NRF24_REG_RF_CH       0x05
#define NRF24_REG_RF_SETUP    0x06
#define NRF24_REG_STATUS      0x07
#define NRF24_REG_OBSERVE_TX  0x08
#define NRF24_REG_RPD         0x09
#define NRF24_REG_RX_ADDR_P0  0x0A
#define NRF24_REG_RX_ADDR_P1  0x0B
#define NRF24_REG_RX_ADDR_P2  0x0C
#define NRF24_REG_RX_ADDR_P3  0x0D
#define NRF24_REG_RX_ADDR_P4  0x0E
#define NRF24_REG_RX_ADDR_P5  0x0F
#define NRF24_REG_TX_ADDR     0x10
#define NRF24_REG_RX_PW_P0    0x11
#define NRF24_REG_RX_PW_P1    0x12
#define NRF24_REG_RX_PW_P2    0x13
#define NRF24_REG_RX_PW_P3    0x14
#define NRF24_REG_RX_PW_P4    0x15
#define NRF24_REG_RX_PW_P5    0x16
#define NRF24_REG_FIFO_STATUS 0x17
#define NRF24_REG_DYNPD       0x1C
#define NRF24_REG_FEATURE     0x1D
 
// nRF24L01命令
#define NRF24_CMD_R_REGISTER    0x00
#define NRF24_CMD_W_REGISTER    0x20
#define NRF24_CMD_R_RX_PAYLOAD  0x61
#define NRF24_CMD_W_TX_PAYLOAD  0xA0
#define NRF24_CMD_FLUSH_TX      0xE1
#define NRF24_CMD_FLUSH_RX      0xE2
#define NRF24_CMD_REUSE_TX_PL   0xE3
#define NRF24_CMD_R_RX_PL_WID   0x60
#define NRF24_CMD_W_ACK_PAYLOAD 0xA8
#define NRF24_CMD_W_TX_PAYLOAD_NOACK 0xB0
#define NRF24_CMD_NOP           0xFF
 
// 配置寄存器位定义
#define NRF24_CONFIG_PRIM_RX   0x01
#define NRF24_CONFIG_PWR_UP    0x02
#define NRF24_CONFIG_CRCO      0x04
#define NRF24_CONFIG_EN_CRC    0x08
#define NRF24_CONFIG_MASK_MAX_RT 0x10
#define NRF24_CONFIG_MASK_TX_DS 0x20
#define NRF24_CONFIG_MASK_RX_DR 0x40
 
// 状态寄存器位定义
#define NRF24_STATUS_TX_FULL   0x01
#define NRF24_STATUS_RX_P_NO   0x0E
#define NRF24_STATUS_MAX_RT    0x10
#define NRF24_STATUS_TX_DS     0x20
#define NRF24_STATUS_RX_DR     0x40
 
// nRF24L01结构体
typedef struct {
    spi_inst_t *spi;
    uint cs_pin;
    uint ce_pin;
    uint irq_pin;
} nrf24l01_t;
 
// 函数原型
void nrf24_init(nrf24l01_t *nrf, spi_inst_t *spi, uint cs_pin, uint ce_pin, uint irq_pin);
void nrf24_ce_digital_write(nrf24l01_t *nrf, bool state);
void nrf24_csn_digital_write(nrf24l01_t *nrf, bool state);
uint8_t nrf24_read_register(nrf24l01_t *nrf, uint8_t reg);
void nrf24_write_register(nrf24l01_t *nrf, uint8_t reg, uint8_t data);
void nrf24_read_buffer(nrf24l01_t *nrf, uint8_t reg, uint8_t *buf, uint8_t len);
void nrf24_write_buffer(nrf24l01_t *nrf, uint8_t reg, uint8_t *buf, uint8_t len);
void nrf24_config(nrf24l01_t *nrf, uint8_t channel, uint8_t payload_size);
void nrf24_rx_mode(nrf24l01_t *nrf);
bool nrf24_data_available(nrf24l01_t *nrf);
void nrf24_read_payload(nrf24l01_t *nrf, uint8_t len, void(*payload_handler)(uint8_t* buf));
void nrf24_reset_status(nrf24l01_t *nrf);
void nrf24_set_rx_address(nrf24l01_t *nrf, uint8_t pipe, uint8_t *address, uint8_t length);
void nrf24_set_tx_address(nrf24l01_t *nrf, uint8_t *address, uint8_t length);
void nrf24_enable_rx_pipe(nrf24l01_t *nrf, uint8_t pipe);
void nrf24_disable_rx_pipe(nrf24l01_t *nrf, uint8_t pipe);
#ifdef __cplusplus
}
#endif
 
#endif // NRF24L01_H