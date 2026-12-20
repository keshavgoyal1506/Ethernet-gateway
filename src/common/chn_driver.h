
#ifndef CHN_DRIVER_H
#define CHN_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {                          // Unique id for each channel
    CHANNEL_ID_UART = 0,
    CHANNEL_ID_SPI,
    CHANNEL_ID_I2C,
    CHANNEL_ID_CAN,
} chn_id_t;

typedef struct {                        // Polling function call back typedef
    chn_id_t channel;
    const uint8_t *data;
    uint16_t len;
} chn_rx_msg;

typedef struct {
//  int (*init)(void);                  // Pointer to the driver's init function
    chn_rx_msg (*poll)(void);      // Pointer to the driver's poll function
} chn_driver_t ;

#endif