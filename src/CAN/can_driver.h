/*
 * can_driver.h
 *
 *  Created on: Dec 30, 2026
 *      Author: rakesh
 */

#ifndef INC_CAN_DRIVER_H_
#define INC_CAN_DRIVER_H_

#include <stdint.h>
#include <stdbool.h>
#include "chn_driver.h"

#define CAN_USE_FREERTOS  0U
#define CAN_PKT_LEN       16U

#define CAN_FLAG_IDE      (1U << 0)
#define CAN_FLAG_RTR      (1U << 1)
#define CAN_FLAG_ERR      (1U << 2)

typedef struct {
    uint32_t tx_ok;
    uint32_t tx_drop;
    uint32_t tx_err;
    uint32_t rx_fifo0;
    uint32_t rx_fifo1;
    uint32_t last_id_f0;
    uint32_t last_id_f1;
    uint32_t rx_ovr;
    uint32_t bus_off;
    uint8_t  tec;
    uint8_t  rec;
    uint8_t  lec;
} can_stats_t;

bool can_init(bool loopback);
bool can_tx(uint32_t id, bool ext, bool rtr, const uint8_t *data, uint8_t dlc);
void can_service(void);
const can_stats_t *can_get_stats(void);

extern const chn_driver_t can_driver;

#endif /* INC_CAN_DRIVER_H_ */
