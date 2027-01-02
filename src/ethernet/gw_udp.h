#ifndef GW_UDP_H
#define GW_UDP_H

/*
 * The ONLY file pair that talks to lwIP (raw UDP API, NO_SYS=1, polling).
 * If you ever move to FreeRTOS, rewrite gw_udp.c with netconn and nothing else changes.
 *
 * Return values: 0 = accepted by lwIP, negative = lwIP err_t (e.g. -4 ERR_RTE).
 */

#include <stdint.h>
#include <stdbool.h>

/* ---- Edit these (or override with -D) -------------------------------------- */
#ifndef GW_DEST_IP_A
#define GW_DEST_IP_A  192         /* receiver: the Pi / BeagleBone / PC            */
#define GW_DEST_IP_B  168
#define GW_DEST_IP_C  10
#define GW_DEST_IP_D  1
#endif
#ifndef GW_DEST_PORT
#define GW_DEST_PORT  50001u
#endif
#ifndef GW_SRC_PORT
#define GW_SRC_PORT   50000u      /* the STM32's own UDP port                      */
#endif
/* ----------------------------------------------------------------------------- */

int  gw_udp_init(void);                                 /* once, after MX_LWIP_Init()            */
bool gw_udp_ready(void);                                /* link up + interface up + has an IP    */
int  gw_udp_send(const uint8_t *data, uint16_t len);    /* one UDP datagram; never blocks long   */

#endif
