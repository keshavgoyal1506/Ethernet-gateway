#ifndef GATEWAY_H
#define GATEWAY_H

/*
 * Polling gateway (no RTOS):
 *   poll every driver  ->  put each message into one datagram buffer (batch)
 *   ->  send the batch over UDP when it is full or 20 ms old.
 *
 * Call gateway_poll() on EVERY pass of the main loop, together with MX_LWIP_Process().
 * Never call it from an interrupt.
 */

#include <stdint.h>
#include "chn_driver.h"

#define GW_NUM_CHANNELS   4u      /* chn_id_t values 0..3 (UART, SPI, I2C, CAN)            */

#ifndef GW_POLL_BURST
#define GW_POLL_BURST     4u      /* max messages taken from ONE driver per pass (fairness) */
#endif
#ifndef GW_BATCH_TIMEOUT_MS
#define GW_BATCH_TIMEOUT_MS 20u   /* send a partly filled datagram after this long          */
#endif

/* Everything worth watching in the debugger (Live Expressions). */
typedef struct {
    uint32_t polled[GW_NUM_CHANNELS];  /* messages received from each channel                */
    uint32_t datagrams_ok;             /* datagrams accepted by lwIP                         */
    uint32_t datagrams_err;            /* datagrams that failed to send                      */
    int32_t  last_err;                 /* last failure: lwIP err_t, or -100 = link not ready */
    uint32_t dropped;                  /* records lost INSIDE the gateway (sum of 3 below)   */
    uint32_t drop_oversize;            /*   payload longer than GW_MAX_PAYLOAD (64)          */
    uint32_t drop_not_ready;           /*   link down / no IP when the record arrived or sent*/
    uint32_t drop_send_fail;           /*   records inside datagrams whose send failed       */
    uint32_t bad_channel;              /* messages with an invalid channel id (ignored)      */
} gateway_stats_t;

extern gateway_stats_t g_gw_stats;

/* drivers: array of pointers to the drivers to poll; NULL entries are skipped. */
void gateway_init(const chn_driver_t *const drivers[], uint32_t count);
void gateway_poll(void);

#endif
