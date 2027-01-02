#ifndef LWIP_TX_POLL_TEST_H
#define LWIP_TX_POLL_TEST_H

#include <stdint.h>

/* Call ONCE, after MX_LWIP_Init() (or lwip_init() + netif setup) has finished. */
void lwip_tx_test_init(void);

/* Call on EVERY pass of the main loop. Sends one datagram per second. Never blocks. */
void lwip_tx_test_poll(void);

/* Watch these in the debugger (Live Expressions) */
extern volatile uint32_t g_tx_ok;       /* sends accepted by lwIP                    */
extern volatile uint32_t g_tx_err;      /* sends that returned an error              */
extern volatile int32_t  g_last_err;    /* last lwIP err_t (0 = none yet)            */
extern volatile uint32_t g_waiting;     /* checks spent waiting for link / IP address */

#endif
