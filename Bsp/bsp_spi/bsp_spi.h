/**
 * @file bsp_spi.h
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-12
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef BSP_SPI_H
#define BSP_SPI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"{
#endif

void bsp_spi_select(void);
void bsp_spi_unselect(void);
void bsp_spi_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len);
void bsp_spi_write(const uint8_t *tx, uint16_t len);


#ifdef __cplusplus
}
#endif


#endif /*BSP_SPI_H*/