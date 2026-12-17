/**
 * @file esc_hw.c
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-12
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "esc_hw.h"
#include "esc.h"

#include "main.h"
#include "stm32f4xx_hal.h"
#include "bsp_spi.h"
#include <stdint.h>
#include <string.h>

/* LAN9252 registers */
#define LAN9252_REG_ID_REV        0x0050u
#define LAN9252_REG_BYTE_TEST     0x0064u
#define LAN9252_CHIP_ID           0x9252u
#define LAN9252_BYTE_TEST_VALUE   0x87654321u
#define ESC_CSR_DATA_REG       0x0300u
#define ESC_CSR_CMD_REG        0x0304u

#define ESC_CSR_CMD_BUSY       (1u << 31)
#define ESC_CSR_CMD_READ       ((1u << 31) | (1u << 30))
#define ESC_CSR_CMD_WRITE      (1u << 31)
#define ESC_CSR_CMD_SIZE(x)    ((uint32_t)(x) << 16)

#define ESC_PRAM_RD_FIFO_REG      0x0000u
#define ESC_PRAM_WR_FIFO_REG      0x0020u
#define ESC_PRAM_RD_ADDR_LEN_REG  0x0308u
#define ESC_PRAM_RD_CMD_REG       0x030Cu
#define ESC_PRAM_WR_ADDR_LEN_REG  0x0310u
#define ESC_PRAM_WR_CMD_REG       0x0314u

#define ESC_PRAM_CMD_BUSY         (1u << 31)
#define ESC_PRAM_CMD_ABORT        (1u << 30)
#define ESC_PRAM_CMD_AVAIL        (1u << 0)
#define ESC_PRAM_CMD_CNT(x)       (((x) >> 8) & 0x1Fu)
#define ESC_PRAM_SIZE(x)          ((uint32_t)(x) << 16)
#define ESC_PRAM_ADDR(x)          ((uint32_t)(x) & 0xFFFFu)

#define ESC_RESET_CTRL_REG   0x01F8u
#define ESC_RESET_CTRL_RST   (1u << 6)
#define ESC_DIGITAL_RST      0x00000001u
#define ESC_HW_CFG_REG       0x0074u
#define ESC_READY            (1u << 27)

void esc_hw_reset(){
    HAL_GPIO_WritePin(LAN9252_RST_GPIO_Port, LAN9252_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(100);
    HAL_GPIO_WritePin(LAN9252_RST_GPIO_Port, LAN9252_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(100);
}

uint32_t esc_hw_read32(uint16_t addr){
    uint8_t cmd[4] = {
        0x0B,
        (uint8_t)(addr >> 8),
        (uint8_t)(addr & 0xFF),
        0x00
    };
    uint8_t dummy[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t data[4] = {0};
    bsp_spi_select();
    bsp_spi_write(cmd, 4U);
    bsp_spi_transfer(dummy, data, 4U);
    bsp_spi_unselect();

    return ((uint32_t)data[0])
         | ((uint32_t)data[1] << 8)
         | ((uint32_t)data[2] << 16)
         | ((uint32_t)data[3] << 24);


}

void esc_hw_write32(uint16_t addr, uint32_t data)
{
    uint8_t tx[7] = {
        0x02,
        (uint8_t)(addr >> 8U),
        (uint8_t)(addr & 0xFFu),
        (uint8_t)(data & 0xFFu),
        (uint8_t)((data >> 8U)  & 0xFFu),
        (uint8_t)((data >> 16U) & 0xFFu),
        (uint8_t)((data >> 24U) & 0xFFu)
    };

    bsp_spi_select();
    bsp_spi_write(tx, 7U);
    bsp_spi_unselect();
}

uint8_t esc_hw_is_lan9252(){
    uint32_t id = esc_hw_read32(LAN9252_REG_ID_REV);
    return (uint8_t)(((id >> 16) == LAN9252_CHIP_ID) && ((id & 0xFF) >= 1));
}

void esc_hw_init(void){

    //1.外部复位：即通过拉低再拉高lan9252的RST引脚强制复位
    esc_hw_reset();

    uint32_t value = 0x00U;
    uint32_t timeout = 100000U;

    //2.数字复位：
    esc_hw_write32(ESC_RESET_CTRL_REG, ESC_DIGITAL_RST);
    do {
        value = esc_hw_read32(ESC_RESET_CTRL_REG);
    } while ((value & ESC_RESET_CTRL_RST) && (--timeout != 0U));
    if(timeout == 0U){
        Error_Handler();
    }

    //3.等BYTE_TEST位正确
    timeout = 100000U;
    do {
        value = esc_hw_read32(LAN9252_REG_BYTE_TEST);
    } while ((value != LAN9252_BYTE_TEST_VALUE) && (--timeout != 0U));
    if(timeout == 0U){
        Error_Handler();
    }

    //4.等HW_CFG.READY:证明ESC从EEPROM配置完成
    timeout = 100000U;
    do {
        value = esc_hw_read32(ESC_HW_CFG_REG);
    } while (((value & ESC_READY) == 0U) && (--timeout != 0U));
    if(timeout == 0U){
        Error_Handler();
    }

    //5.读取lan9252的id
    if(!esc_hw_is_lan9252()){
        Error_Handler();
    }
}

void esc_hw_read_csr(uint16_t addr, void *buf, uint16_t len){
    uint32_t cmd = 0;
    uint32_t value = 0;
    uint32_t timeout = 100000U;

    if((addr >= 0x1000U) || ((len != 1U) && (len != 2U) && (len != 4U))){
        Error_Handler();
    }

    cmd = ESC_CSR_CMD_READ | ESC_CSR_CMD_SIZE(len) | addr;
    esc_hw_write32(ESC_CSR_CMD_REG, cmd);
    while(esc_hw_read32(ESC_CSR_CMD_REG) & ESC_CSR_CMD_BUSY){
        if(--timeout == 0U){
            Error_Handler();
        }
    }
    value = esc_hw_read32(ESC_CSR_DATA_REG);
    memcpy(buf, &value, len);

}

void esc_hw_write_csr(uint16_t addr, const void *buf, uint16_t len){
    uint32_t cmd = 0;
    uint32_t value = 0;
    uint32_t timeout = 100000U;

    if((addr >= 0x1000U) || ((len != 1U) && (len != 2U) && (len != 4U))){
        Error_Handler();
    }

    memcpy(&value, buf, len);
    esc_hw_write32(ESC_CSR_DATA_REG, value);

    cmd = ESC_CSR_CMD_WRITE | ESC_CSR_CMD_SIZE(len) | addr;
    esc_hw_write32(ESC_CSR_CMD_REG, cmd);
    while(esc_hw_read32(ESC_CSR_CMD_REG) & ESC_CSR_CMD_BUSY){
        if(--timeout == 0U){
            Error_Handler();
        }
    }


}

static void esc_hw_pram_wait_not_busy(uint16_t cmd_reg)
{
    uint32_t timeout = 100000u;

    while (esc_hw_read32(cmd_reg) & ESC_PRAM_CMD_BUSY) {
        if (--timeout == 0u) {
            Error_Handler();
        }
    }
}

static uint32_t esc_hw_pram_wait_avail(uint16_t cmd_reg)
{
    uint32_t timeout = 100000u;
    uint32_t value;

    while (((value = esc_hw_read32(cmd_reg)) & ESC_PRAM_CMD_AVAIL) == 0u) {
        if (--timeout == 0u) {
            Error_Handler();
        }
    }
    return value;
}

static void esc_hw_pram_abort(uint16_t cmd_reg)
{
    esc_hw_write32(cmd_reg, ESC_PRAM_CMD_ABORT);
    esc_hw_pram_wait_not_busy(cmd_reg);
}

void esc_hw_read_pram(uint16_t addr, void *buf, uint16_t len){

    if((uint32_t)addr < 0x1000U || (len == 0U) ||
         ((uint32_t)addr + (uint32_t)len) > 0x2000){
        Error_Handler();
    }

    uint8_t *out = (uint8_t*)buf;

    esc_hw_pram_abort(ESC_PRAM_RD_CMD_REG);

    esc_hw_write32(ESC_PRAM_RD_ADDR_LEN_REG, ESC_PRAM_SIZE(len) | ESC_PRAM_ADDR(addr));
    esc_hw_write32(ESC_PRAM_RD_CMD_REG, ESC_PRAM_CMD_BUSY);

    uint32_t status = esc_hw_pram_wait_avail(ESC_PRAM_RD_CMD_REG);
    uint32_t cnt = ESC_PRAM_CMD_CNT(status);

    uint16_t remaining = len;
    uint16_t offset = 0U;
    uint8_t first = (uint8_t)(addr & 0x03U);  
    while (remaining > 0U) {
        if(cnt == 0U){
            status = esc_hw_pram_wait_avail(ESC_PRAM_RD_CMD_REG);
            cnt = ESC_PRAM_CMD_CNT(status);
        }

        uint32_t word = esc_hw_read32(ESC_PRAM_RD_FIFO_REG);
        cnt--;

        uint8_t n = 0U;
        if(offset == 0U){
            n = ((4U - first) > remaining) ? remaining : 4U - first;
            memcpy(out, ((uint8_t*)&word) + first, n);
        } else {
            n = (remaining > 4U) ? 4U : remaining;
            memcpy(out + offset, &word, n);
        }
        remaining -= n;
        offset += n;
    }

    esc_hw_pram_wait_not_busy(ESC_PRAM_RD_CMD_REG);


}

void esc_hw_write_pram(uint16_t addr, void *buf, uint16_t len){
    
    if((uint32_t)addr < 0x1000U || (len == 0U) ||
         ((uint32_t)addr + (uint32_t)len) > 0x2000){
        Error_Handler();
    }

    const uint8_t *in = (const uint8_t*)buf;
    
    esc_hw_pram_abort(ESC_PRAM_WR_CMD_REG);
    esc_hw_write32(ESC_PRAM_WR_ADDR_LEN_REG, ESC_PRAM_ADDR(addr) | ESC_PRAM_SIZE(len));
    esc_hw_write32(ESC_PRAM_WR_CMD_REG, ESC_PRAM_CMD_BUSY);

    uint32_t status = esc_hw_pram_wait_avail(ESC_PRAM_WR_CMD_REG);
    uint32_t cnt = ESC_PRAM_CMD_CNT(status);
    uint32_t remaining = len;
    uint8_t first = ((uint8_t)addr & 0x03);
    uint32_t offset = 0U;

    while (remaining > 0U) {

        if(cnt == 0U){
            status = esc_hw_pram_wait_avail(ESC_PRAM_WR_CMD_REG);
            cnt = ESC_PRAM_CMD_CNT(status);
        }

        uint8_t n = 0;
        uint32_t word = 0;

        if(offset == 0U){
            n = ((4 - first) > remaining) ? remaining : (4 - first); 
            memcpy(((uint8_t*)&word) + first, in, n);         
        } else {
            n = (remaining > 4U) ? 4U : remaining;
            memcpy(&word, in + offset, n);
        }

        esc_hw_write32(ESC_PRAM_WR_FIFO_REG, word);
        offset += n;
        remaining -= n;
        cnt--;

    }

    esc_hw_pram_wait_not_busy(ESC_PRAM_WR_CMD_REG);

}

void ESC_read(uint16_t address, void *buf, uint16_t len){
    if(len == 0U){
        return;
    }

    if(address >= 0x1000U){
        esc_hw_read_pram(address, buf, len);
    } else {
        uint8_t *out = (uint8_t*)buf;
        uint16_t current_addr = address;
        uint16_t remaining = len;

        while(remaining > 0U){
            uint16_t size = (remaining > 4U) ? 4U : remaining;
            
            if((current_addr & 0x01) != 0U){
                size = 1U;
            } 
            else if((current_addr & 0x02) != 0U){
                size = ((size & 0x01) != 0U) ? 1U : 2U; 
            }
            else if(size == 3U){
                size = 1U;
            }

            esc_hw_read_csr(current_addr, out, size);
            out += size;
            current_addr += size;
            remaining -= size;
        }
    }
    /* 仿 ET1100：每次访问后提供 AL_EVENT，供 SOES 的 DIG_process 判断事件 */
    esc_hw_read_csr(ESCREG_ALEVENT,
                    (void *)&ESCvar.ALevent,
                    sizeof(ESCvar.ALevent));
    ESCvar.ALevent = etohl(ESCvar.ALevent);
    
}

void ESC_write(uint16_t address, void *buf, uint16_t len){
    if(len == 0U){
        return;
    }

    if(address >= 0x1000U){
        esc_hw_write_pram(address, buf, len);
    } else {

        const uint8_t *in = (const uint8_t*)buf;
        uint16_t current_addr = address;
        uint16_t remaining = len;

        while(remaining > 0U){
            uint16_t size = (remaining > 4U) ? 4U : remaining;
            
            if((current_addr & 0x01) != 0U){
                size = 1U;
            } 
            else if((current_addr & 0x02) != 0U){
                size = ((size & 0x01) != 0U) ? 1U : 2U; 
            }
            else if(size == 3U){
                size = 1U;
            }

            esc_hw_write_csr(current_addr, in, size);
            in += size;
            current_addr += size;
            remaining -= size;
        }
    }
    esc_hw_read_csr(ESCREG_ALEVENT,
                    (void *)&ESCvar.ALevent,
                    sizeof(ESCvar.ALevent));
    ESCvar.ALevent = etohl(ESCvar.ALevent);

}

void ESC_init(const esc_cfg_t *cfg)
{
    (void)cfg;          /* 现在不用 cfg，避免未使用参数警告 */
    esc_hw_init();      /* LAN9252 复位 + ID 自检 */
}

void ESC_reset(void)
{
    esc_hw_reset();
}