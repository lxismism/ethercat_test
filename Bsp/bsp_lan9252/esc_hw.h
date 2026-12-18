/**
 * @file esc_hw.h
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-12
 * 
 * @copyright Copyright (c) 2026
 * 特别鸣谢：Keten/py/大帅将军
 */

#ifndef ESC_HW_H
#define ESC_HW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"{
#endif


void esc_hw_reset(void);
uint32_t esc_hw_read32(uint16_t addr);
void esc_hw_write32(uint16_t addr, uint32_t data);
uint8_t esc_hw_is_lan9252(void);
void esc_hw_init(void);

void esc_hw_read_csr(uint16_t addr, void *buf, uint16_t len);
void esc_hw_write_csr(uint16_t addr, const void *buf, uint16_t len);

void esc_hw_read_pram(uint16_t addr, void *buf, uint16_t len);
void esc_hw_write_pram(uint16_t addr, void *buf, uint16_t len);


#ifdef __cplusplus
}
#endif


#endif //ESC_HW_H