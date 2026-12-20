
#ifndef BUS_DRIVER_H
#define BUS_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

// Unique id for each channel
typedef enum {
    CHANNEL_ID_UART = 0,
    CHANNEL_ID_SPI,
    CHANNEL_ID_I2C,
    CHANNEL_ID_CAN,
} chn_id_t;

// polling function call back typedef
typedef void (*chn_rx_callback_t)(chn_id_t bus, const uint8_t *data, uint16_t len);

typedef struct {
    chn_id_t id;
    bool (*init)(chn_rx_callback_t cb); // Pointer to the driver's init function
    void (*poll)(void);                 // Pointer to the driver's poll function
} chn_driver_t;

extern const chn_driver_t uart_driver;
extern const chn_driver_t spi_driver;
extern const chn_driver_t i2c_driver;
extern const chn_driver_t can_driver;

#endif