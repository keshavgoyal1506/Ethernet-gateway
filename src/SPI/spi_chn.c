/**
 * @file    spi_chn.c
 * @brief   Phase 1 SPI channel driver, same interface as uart_chn (chn_driver.h).
 *
 * Board setup (CubeMX):
 *   SPI1 Full-Duplex Master, Hardware NSS = Disable, 8 bit, MSB first,
 *   prescaler 64 (1.3125 Mbit/s), CPOL Low, CPHA 1 Edge (mode 0).
 *   Pins: SCK = PB3, MISO = PB4, MOSI = PB5 (PA7 is used by Ethernet).
 *   CS  = PE7, GPIO_Output, initial level High.
 *   SYS -> Debug = Serial Wire (PB3/PB4 are also debug pins).
 *
 * Test without a sensor: jumper PB5 (MOSI) -> PB4 (MISO). Every poll then
 * returns exactly the bytes in spi_tx, which change by one each poll.
 * With a real sensor, put its read command in spi_tx instead.
 *
 * Same memory rule as the UART driver: on success, .data is malloc'd and the
 * caller must free() it. On failure, .data = NULL and .len = 0.
 */
#include "main.h"
#include "chn_driver.h"
#include <stdlib.h>

#define SPI_MSG_SIZE     16u
#define SPI_TIMEOUT_MS   10u
#define SPI_CS_PORT      GPIOE
#define SPI_CS_PIN       GPIO_PIN_7

extern SPI_HandleTypeDef hspi1;

static chn_rx_msg spi_empty(void)
{
    return (chn_rx_msg){ .channel = CHANNEL_ID_SPI, .data = NULL, .len = 0 };
}

chn_rx_msg spi_poll(void)
{
    static uint8_t spi_tx[SPI_MSG_SIZE];
    static uint8_t counter;

    uint8_t *buff = malloc(SPI_MSG_SIZE);
    if (!buff) {
        return spi_empty();
    }

    /* Test pattern: counter, counter+1, ... so each poll's data is different. */
    for (uint16_t i = 0; i < SPI_MSG_SIZE; i++) {
        spi_tx[i] = (uint8_t)(counter + i);
    }
    counter++;

    HAL_GPIO_WritePin(SPI_CS_PORT, SPI_CS_PIN, GPIO_PIN_RESET);   /* select   */
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(&hspi1, spi_tx, buff,
                                                       SPI_MSG_SIZE, SPI_TIMEOUT_MS);
    HAL_GPIO_WritePin(SPI_CS_PORT, SPI_CS_PIN, GPIO_PIN_SET);     /* deselect */

    if (status != HAL_OK) {
        free(buff);
        return spi_empty();
    }

    return (chn_rx_msg){
        .channel = CHANNEL_ID_SPI,
        .data = buff,
        .len = SPI_MSG_SIZE,
    };
}

chn_driver_t spi_driver = {
    .poll = spi_poll,
};
