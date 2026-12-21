/**
 * @file    i2c_chn.c
 * @brief   Phase 1 I2C channel driver, same interface as uart_chn (chn_driver.h).
 *
 * Board setup (CubeMX):
 *   I2C1, Standard Mode 100 kHz, 7-bit addressing.
 *   Pins: SCL = PB6, SDA = PB9 (the Discovery board's own I2C1 pins,
 *   with pull-ups already fitted on the board).
 *   PD4 = GPIO_Output, initial level High (releases the audio chip from reset).
 *
 * Test without buying a sensor: the STM32F4 Discovery has a CS43L22 audio
 * chip on I2C1 at address 0x94 (8-bit form, = 0x4A 7-bit). Its register 0x01
 * is the chip ID. Expected value: (data[0] & 0xF8) == 0xE0.
 * With a real sensor, change I2C_DEV_ADDR, I2C_START_REG and I2C_MSG_SIZE.
 *
 * Same memory rule as the UART driver: on success, .data is malloc'd and the
 * caller must free() it. On failure, .data = NULL and .len = 0.
 */
#include "main.h"
#include "chn_driver.h"
#include <stdlib.h>

#define I2C_DEV_ADDR     0x94u    /* HAL wants the 7-bit address shifted left by 1 */
#define I2C_START_REG    0x01u    /* CS43L22 chip ID register                       */
#define I2C_MSG_SIZE     1u
#define I2C_TIMEOUT_MS   10u

extern I2C_HandleTypeDef hi2c1;

static chn_rx_msg i2c_empty(void)
{
    return (chn_rx_msg){ .channel = CHANNEL_ID_I2C, .data = NULL, .len = 0 };
}

chn_rx_msg i2c_poll(void)
{
    uint8_t *buff = malloc(I2C_MSG_SIZE);
    if (!buff) {
        return i2c_empty();
    }

    /* START, address+W, register, repeated START, address+R, read N bytes, STOP. */
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, I2C_DEV_ADDR, I2C_START_REG,
                                                I2C_MEMADD_SIZE_8BIT, buff,
                                                I2C_MSG_SIZE, I2C_TIMEOUT_MS);
    if (status != HAL_OK) {
        free(buff);
        return i2c_empty();
    }

    return (chn_rx_msg){
        .channel = CHANNEL_ID_I2C,
        .data = buff,
        .len = I2C_MSG_SIZE,
    };
}

chn_driver_t i2c_driver = {
    .poll = i2c_poll,
};
