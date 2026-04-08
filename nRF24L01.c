#include "nRF24L01.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <string.h>
 
// 初始化nRF24L01模块
void nrf24_init(nrf24l01_t *nrf, spi_inst_t *spi, uint cs_pin, uint ce_pin, uint irq_pin) {
    nrf->spi = spi;
    nrf->cs_pin = cs_pin;
    nrf->ce_pin = ce_pin;
    nrf->irq_pin = irq_pin;
    
    // 初始化GPIO引脚
    gpio_init(nrf->cs_pin);
    gpio_set_dir(nrf->cs_pin, GPIO_OUT);
    gpio_put(nrf->cs_pin, 1);  // CS高电平
    
    gpio_init(nrf->ce_pin);
    gpio_set_dir(nrf->ce_pin, GPIO_OUT);
    gpio_put(nrf->ce_pin, 0);  // CE低电平
    
    if (nrf->irq_pin != 0xFF) {
        gpio_init(nrf->irq_pin);
        gpio_set_dir(nrf->irq_pin, GPIO_IN);
        gpio_pull_up(nrf->irq_pin);
    }
    
    // 等待模块稳定
    sleep_ms(100);
}
 
// CE引脚控制
void nrf24_ce_digital_write(nrf24l01_t *nrf, bool state) {
    gpio_put(nrf->ce_pin, state);
}
 
// CSN引脚控制
void nrf24_csn_digital_write(nrf24l01_t *nrf, bool state) {
    gpio_put(nrf->cs_pin, state);
}
 
// 读取寄存器
uint8_t nrf24_read_register(nrf24l01_t *nrf, uint8_t reg) {
    uint8_t data;
    nrf24_read_buffer(nrf, reg, &data, 1);
    return data;
}
 
// 写入寄存器
void nrf24_write_register(nrf24l01_t *nrf, uint8_t reg, uint8_t data) {
    nrf24_write_buffer(nrf, reg, &data, 1);
}
 
// 读取缓冲区
void nrf24_read_buffer(nrf24l01_t *nrf, uint8_t reg, uint8_t *buf, uint8_t len) {
    uint8_t cmd = NRF24_CMD_R_REGISTER | reg;
    
    nrf24_csn_digital_write(nrf, 0);
    spi_write_blocking(nrf->spi, &cmd, 1);
    spi_read_blocking(nrf->spi, NRF24_CMD_NOP, buf, len);
    nrf24_csn_digital_write(nrf, 1);
}
 
// 写入缓冲区
void nrf24_write_buffer(nrf24l01_t *nrf, uint8_t reg, uint8_t *buf, uint8_t len) {
    uint8_t cmd = NRF24_CMD_W_REGISTER | reg;
    
    nrf24_csn_digital_write(nrf, 0);
    spi_write_blocking(nrf->spi, &cmd, 1);
    spi_write_blocking(nrf->spi, buf, len);
    nrf24_csn_digital_write(nrf, 1);
}
 
// 设置接收地址
void nrf24_set_rx_address(nrf24l01_t *nrf, uint8_t pipe, uint8_t *address, uint8_t length) {
    if (pipe > 5) return; // 只支持管道0-5
    
    // 管道0和1需要完整的地址长度，管道2-5只使用LSB
    if (pipe <= 1) {
        nrf24_write_buffer(nrf, NRF24_REG_RX_ADDR_P0 + pipe, address, length);
    } else {
        nrf24_write_register(nrf, NRF24_REG_RX_ADDR_P0 + pipe, address[0]);
    }
}

// 设置发送地址
void nrf24_set_tx_address(nrf24l01_t *nrf, uint8_t *address, uint8_t length) {
    nrf24_write_buffer(nrf, NRF24_REG_TX_ADDR, address, length);
}

// 启用接收管道
void nrf24_enable_rx_pipe(nrf24l01_t *nrf, uint8_t pipe) {
    if (pipe > 5) return;
    
    uint8_t en_rxaddr = nrf24_read_register(nrf, NRF24_REG_EN_RXADDR);
    en_rxaddr |= (1 << pipe);
    nrf24_write_register(nrf, NRF24_REG_EN_RXADDR, en_rxaddr);
}

// 禁用接收管道
void nrf24_disable_rx_pipe(nrf24l01_t *nrf, uint8_t pipe) {
    if (pipe > 5) return;
    
    uint8_t en_rxaddr = nrf24_read_register(nrf, NRF24_REG_EN_RXADDR);
    en_rxaddr &= ~(1 << pipe);
    nrf24_write_register(nrf, NRF24_REG_EN_RXADDR, en_rxaddr);
}

// 禁用CRC校验
void nrf24_disable_crc(nrf24l01_t *nrf) {
    // 读取当前配置
    uint8_t config = nrf24_read_register(nrf, NRF24_REG_CONFIG);
    
    // 清除EN_CRC位来禁用CRC
    config &= ~NRF24_CONFIG_EN_CRC;
    
    // 写入新配置
    nrf24_write_register(nrf, NRF24_REG_CONFIG, config);
}

// 启用CRC校验
void nrf24_enable_crc(nrf24l01_t *nrf, bool two_byte_crc) {
    // 读取当前配置
    uint8_t config = nrf24_read_register(nrf, NRF24_REG_CONFIG);
    
    // 设置EN_CRC位来启用CRC
    config |= NRF24_CONFIG_EN_CRC;
    
    // 设置CRC长度
    if (two_byte_crc) {
        config |= NRF24_CONFIG_CRCO;  // 2字节CRC
    } else {
        config &= ~NRF24_CONFIG_CRCO; // 1字节CRC
    }
    
    // 写入新配置
    nrf24_write_register(nrf, NRF24_REG_CONFIG, config);
}

// 检查CRC是否启用
bool nrf24_is_crc_enabled(nrf24l01_t *nrf) {
    uint8_t config = nrf24_read_register(nrf, NRF24_REG_CONFIG);
    return (config & NRF24_CONFIG_EN_CRC) != 0;
}

// 设置RF频道 (0-125)
void nrf24_set_channel(nrf24l01_t *nrf, uint8_t channel) {
    if (channel > 125) channel = 125; // 限制最大频道
    
    nrf24_write_register(nrf, NRF24_REG_RF_CH, channel);
    
    // 计算实际频率
    uint32_t frequency = 2400 + channel; // MHz
}

// 获取当前RF频道
uint8_t nrf24_get_channel(nrf24l01_t *nrf) {
    return nrf24_read_register(nrf, NRF24_REG_RF_CH);
}

// 设置数据速率
// void nrf24_set_data_rate(nrf24l01_t *nrf, uint8_t data_rate) {
//     uint8_t rf_setup = nrf24_read_register(nrf, NRF24_REG_RF_SETUP);
    
//     // 清除数据速率位
//     rf_setup &= ~0x28; // 清除RF_DR_LOW和RF_DR_HIGH位
    
//     // 设置新的数据速率
//     switch (data_rate) {
//         case 0: // 1Mbps (默认)
//             // 00 - 1Mbps
//             break;
//         case 1: // 2Mbps
//             rf_setup |= 0x08; // RF_DR_HIGH = 1
//             break;
//         case 2: // 250kbps
//             rf_setup |= 0x20; // RF_DR_LOW = 1
//             break;
//         default:
//             break;
//     }
    
//     nrf24_write_register(nrf, NRF24_REG_RF_SETUP, rf_setup);
    
//     // 打印设置结果
//     const char* rate_names[] = {"1Mbps", "2Mbps", "250kbps"};
// }

// 获取当前数据速率
uint8_t nrf24_get_data_rate(nrf24l01_t *nrf) {
    uint8_t rf_setup = nrf24_read_register(nrf, NRF24_REG_RF_SETUP);
    
    if (rf_setup & 0x20) { // RF_DR_LOW = 1
        return 2; // 250kbps
    } else if (rf_setup & 0x08) { // RF_DR_HIGH = 1
        return 1; // 2Mbps
    } else {
        return 0; // 1Mbps
    }
}

// 设置为发送模式
void nrf24_tx_mode(nrf24l01_t *nrf) {
    nrf24_ce_digital_write(nrf, 0);
    
    // 读取当前配置
    uint8_t config = nrf24_read_register(nrf, NRF24_REG_CONFIG);
    
    // 清除PRIM_RX位，设置为发送模式
    config &= ~NRF24_CONFIG_PRIM_RX;
    config |= NRF24_CONFIG_PWR_UP;
    
    // 写入新配置
    nrf24_write_register(nrf, NRF24_REG_CONFIG, config);
    
    // 清空TX FIFO
    nrf24_write_register(nrf, NRF24_CMD_FLUSH_TX, 0xFF);
    
    // 清空状态寄存器
    nrf24_write_register(nrf, NRF24_REG_STATUS, 0x70);
    
}

// 发送数据包（带自动应答）
bool nrf24_send_packet(nrf24l01_t *nrf, uint8_t *data, uint8_t length) {
    // 切换到发送模式
    nrf24_tx_mode(nrf);
    
    // 写入数据到TX FIFO
    uint8_t cmd = NRF24_CMD_W_TX_PAYLOAD;
    
    nrf24_csn_digital_write(nrf, 0);
    spi_write_blocking(nrf->spi, &cmd, 1);
    spi_write_blocking(nrf->spi, data, length);
    nrf24_csn_digital_write(nrf, 1);
    
    // 启动发送（CE引脚高电平至少10us）
    nrf24_ce_digital_write(nrf, 1);
    sleep_us(15); // 保持15us
    nrf24_ce_digital_write(nrf, 0);
    
    // 等待发送完成或超时
    uint32_t start_time = to_ms_since_boot(get_absolute_time());
    
    while (to_ms_since_boot(get_absolute_time()) - start_time < 100) {
        uint8_t status = nrf24_read_register(nrf, NRF24_REG_STATUS);
        
        if (status & NRF24_STATUS_TX_DS) {
            // 发送成功
            nrf24_write_register(nrf, NRF24_REG_STATUS, NRF24_STATUS_TX_DS);
            return true;
        }
        
        if (status & NRF24_STATUS_MAX_RT) {
            // 最大重传次数超限
            nrf24_write_register(nrf, NRF24_REG_STATUS, NRF24_STATUS_MAX_RT);
            nrf24_write_register(nrf, NRF24_CMD_FLUSH_TX, 0xFF);
            return false;
        }
        
        sleep_ms(1);
    }
    
    return false;
}

// 发送数据包（不带自动应答）
bool nrf24_send_packet_no_ack(nrf24l01_t *nrf, uint8_t *data, uint8_t length) {
    if (length > 32) {
        return false;
    }
    
    // 切换到发送模式
    nrf24_tx_mode(nrf);
    
    // 写入数据到TX FIFO（不带ACK）
    uint8_t cmd = NRF24_CMD_W_TX_PAYLOAD_NOACK;
    
    nrf24_csn_digital_write(nrf, 0);
    spi_write_blocking(nrf->spi, &cmd, 1);
    spi_write_blocking(nrf->spi, data, length);
    nrf24_csn_digital_write(nrf, 1);
    
    // 启动发送
    nrf24_ce_digital_write(nrf, 1);
    sleep_us(15);
    nrf24_ce_digital_write(nrf, 0);
    
    // 等待发送完成（不等待ACK）
    sleep_ms(5);
    
    uint8_t status = nrf24_read_register(nrf, NRF24_REG_STATUS);
    if (status & NRF24_STATUS_TX_DS) {
        nrf24_write_register(nrf, NRF24_REG_STATUS, NRF24_STATUS_TX_DS);
        return true;
    }
    
    return false;
}

// 检查是否正在发送
bool nrf24_is_sending(nrf24l01_t *nrf) {
    uint8_t status = nrf24_read_register(nrf, NRF24_REG_STATUS);
    
    // 如果TX FIFO不为空且没有发送完成标志，说明正在发送
    uint8_t fifo_status = nrf24_read_register(nrf, NRF24_REG_FIFO_STATUS);
    
    return !(fifo_status & 0x10) && !(status & (NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT));
}

// 等待发送完成
void nrf24_wait_tx_complete(nrf24l01_t *nrf) {
    uint32_t start_time = to_ms_since_boot(get_absolute_time());
    
    while (nrf24_is_sending(nrf)) {
        if (to_ms_since_boot(get_absolute_time()) - start_time > 1000) {
            break;
        }
        sleep_ms(1);
    }
}

// 设置重传参数
void nrf24_set_retransmission(nrf24l01_t *nrf, uint8_t retries, uint16_t delay_us) {
    if (retries > 15) retries = 15;
    
    // 计算延迟参数（250us步进）
    uint8_t ard = 0;
    if (delay_us <= 250) ard = 0;
    else if (delay_us <= 500) ard = 1;
    else if (delay_us <= 750) ard = 2;
    else if (delay_us <= 1000) ard = 3;
    else if (delay_us <= 1250) ard = 4;
    else if (delay_us <= 1500) ard = 5;
    else if (delay_us <= 1750) ard = 6;
    else ard = 7; // 2000-4000us
    
    uint8_t setup_retr = (ard << 4) | (retries & 0x0F);
    nrf24_write_register(nrf, NRF24_REG_SETUP_RETR, setup_retr);
    
}

// 设置发射功率
void nrf24_set_power(nrf24l01_t *nrf, uint8_t power_level) {
    if (power_level > 3) power_level = 3;
    
    uint8_t rf_setup = nrf24_read_register(nrf, NRF24_REG_RF_SETUP);
    
    // 清除功率位
    rf_setup &= ~0x06;
    
    // 设置新的功率级别
    rf_setup |= (power_level << 1);
    
    nrf24_write_register(nrf, NRF24_REG_RF_SETUP, rf_setup);
    
    const char* power_names[] = {"-18dBm", "-12dBm", "-6dBm", "0dBm"};
}

// 配置nRF24L01
void nrf24_config(nrf24l01_t *nrf, uint8_t channel, uint8_t payload_size) {
    // 关闭模块
    nrf24_ce_digital_write(nrf, 0);

    // 写入配置寄存器
    // nrf24_enable_crc(nrf, false);
    nrf24_disable_crc(nrf);
    
    // 设置自动应答
    nrf24_write_register(nrf, NRF24_REG_EN_AA, 0x00);   // 禁止通道自动应答
    // 关闭特性
    nrf24_write_register(nrf, NRF24_REG_DYNPD, 0);
    nrf24_write_register(nrf, NRF24_REG_FEATURE, 0);
    
    // 设置接收地址
    nrf24_write_register(nrf, NRF24_REG_EN_RXADDR, 0x01);  // 使能通道0接收
    
    // 设置重传
    nrf24_write_register(nrf, NRF24_REG_SETUP_RETR, 0x1A); // 500us重传延迟，10次重传
    
    // 设置RF频道
    nrf24_write_register(nrf, NRF24_REG_RF_CH, channel);
    
    // 设置RF参数：2Mbps，0dBm
    nrf24_write_register(nrf, NRF24_REG_RF_SETUP, 0x06); // 1Mbps
    
    // 设置地址宽度
    // nrf24_write_register(nrf, NRF24_REG_SETUP_AW, 0x03);   // 5字节地址宽度
    nrf24_write_register(nrf, NRF24_REG_SETUP_AW, 0x02);   // 4字节地址宽度
    uint8_t rx_addr[4] = {0xbd, 0xbd, 0xbd, 0xbd};
    // 设置接收地址（通道0）
    nrf24_write_buffer(nrf, NRF24_REG_RX_ADDR_P0, rx_addr, 4);
    // 设置接收数据长度
    nrf24_write_register(nrf, NRF24_REG_RX_PW_P0, payload_size);
    // 设置发送地址
    nrf24_write_buffer(nrf, NRF24_REG_TX_ADDR, rx_addr, 4);
    
    // 清空状态寄存器
    nrf24_write_register(nrf, NRF24_REG_STATUS, 0x70);
    
    // 清空FIFO
    nrf24_write_register(nrf, NRF24_CMD_FLUSH_RX, 0xFF);
    nrf24_write_register(nrf, NRF24_CMD_FLUSH_TX, 0xFF);
    
    // 上电并设置为接收模式
    nrf24_rx_mode(nrf);
    
    // 等待模块稳定
    sleep_ms(5);
    
    // 使能接收
    nrf24_ce_digital_write(nrf, 1);
}
 
// 设置为接收模式
void nrf24_rx_mode(nrf24l01_t *nrf) {
    nrf24_ce_digital_write(nrf, 0);
    
    uint8_t config = nrf24_read_register(nrf, NRF24_REG_CONFIG);
    config |= NRF24_CONFIG_PWR_UP | NRF24_CONFIG_PRIM_RX;
    nrf24_write_register(nrf, NRF24_REG_CONFIG, config);
    
    nrf24_ce_digital_write(nrf, 1);
    
    sleep_ms(1);
}
 
// 检查是否有数据可用
bool nrf24_data_available(nrf24l01_t *nrf) {
    uint8_t status = nrf24_read_register(nrf, NRF24_REG_STATUS);
    // 检查RX_DR标志位
    if (status & NRF24_STATUS_RX_DR) {
        return true;
    }
    uint8_t fifo_status = 0;
    fifo_status = nrf24_read_register(nrf, NRF24_REG_FIFO_STATUS);
    if (!(fifo_status & 0x01)) {
        return true;
    }
    return false;
}
 
// 读取接收到的数据
uint8_t payload[32];
void nrf24_read_payload(nrf24l01_t *nrf, uint8_t len, void(*payload_handler)(uint8_t* buf)) {
    uint8_t cmd = NRF24_CMD_R_RX_PAYLOAD;
    do {
        nrf24_csn_digital_write(nrf, 0);
        spi_write_blocking(nrf->spi, &cmd, 1);
        spi_read_blocking(nrf->spi, NRF24_CMD_NOP, payload, len);
        nrf24_csn_digital_write(nrf, 1);
        // 处理接收到的数据
        payload_handler(payload);
        // // 检查RX FIFO是否为空
        uint8_t fifo_status = 0;
        fifo_status = nrf24_read_register(nrf, NRF24_REG_FIFO_STATUS);
        if ((fifo_status & 0x01)) {
            break;
        }
    } while (true);  // RX FIFO不为空
    
    // 清除RX_DR标志位
    nrf24_write_register(nrf, NRF24_REG_STATUS, NRF24_STATUS_RX_DR);
}
 
// 重置状态寄存器
void nrf24_reset_status(nrf24l01_t *nrf) {
    nrf24_write_register(nrf, NRF24_REG_STATUS, 0x70);
}