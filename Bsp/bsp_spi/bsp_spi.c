/**
 * @file bsp_spi.c
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-12
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "bsp_spi.h"

#include "main.h"
#include "spi.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_spi.h"

extern SPI_HandleTypeDef hspi1;

void bsp_spi_select(){
    HAL_GPIO_WritePin(LAN9252_CS_GPIO_Port, LAN9252_CS_Pin, GPIO_PIN_RESET);
}

void bsp_spi_unselect(){
    HAL_GPIO_WritePin(LAN9252_CS_GPIO_Port, LAN9252_CS_Pin, GPIO_PIN_SET);
}

void bsp_spi_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len){
    (void)HAL_SPI_TransmitReceive(&hspi1, tx, rx, len, 100);
}

void bsp_spi_write(const uint8_t *tx, uint16_t len){
    (void)HAL_SPI_Transmit(&hspi1, tx, len, 100);
}
