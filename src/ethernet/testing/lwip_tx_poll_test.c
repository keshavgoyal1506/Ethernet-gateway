/*
 * Minimal lwIP transmit test, NO_SYS=1 (no FreeRTOS), raw UDP API.
 * Sends "hello from STM32 #N" once per second.
 *
 * Needs: LWIP_UDP = 1, a static IP, and a main loop that keeps lwIP running
 * (see the main-loop example in the notes).
 */
#include "lwip_tx_poll_test.h"
#include <stdio.h>

#include "lwip.h"              /* CubeMX file: declares  extern struct netif gnetif;  */
#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "lwip/sys.h"          /* sys_now(): millisecond clock lwIP already needs    */

/* ---- Edit these ------------------------------------------------------------ */
#define DEST_IP_A   192        /* the Pi / PC that receives the data               */
#define DEST_IP_B   168
#define DEST_IP_C   10
#define DEST_IP_D   1
#define DEST_PORT   50001u
#define SRC_PORT    50000u     /* STM32's own UDP port                             */
#define SEND_PERIOD_MS  1000u
#define TEST_NETIF  (&gnetif)  /* CubeMX names the interface "gnetif"              */
/* ---------------------------------------------------------------------------- */

volatile uint32_t g_tx_ok;
volatile uint32_t g_tx_err;
volatile int32_t  g_last_err;
volatile uint32_t g_waiting;

static struct udp_pcb *s_pcb;
static ip_addr_t       s_dst;
static uint32_t        s_next_ms;
static uint32_t        s_count;

/* True when the interface is up, the cable link is up, and we have an IP address. */
static int netif_ready(void)
{
    return netif_is_up(TEST_NETIF) &&
           netif_is_link_up(TEST_NETIF) &&
           !ip4_addr_isany_val(*netif_ip4_addr(TEST_NETIF));
}

void lwip_tx_test_init(void)
{
    IP4_ADDR(&s_dst, DEST_IP_A, DEST_IP_B, DEST_IP_C, DEST_IP_D);

    s_pcb = udp_new();                                /* NULL = out of memory                 */
    if (s_pcb == NULL) { g_last_err = ERR_MEM; return; }

    err_t err = udp_bind(s_pcb, IP_ADDR_ANY, SRC_PORT);
    if (err != ERR_OK) {                              /* e.g. ERR_USE: port already taken     */
        g_last_err = err;
        udp_remove(s_pcb);
        s_pcb = NULL;
    }
}

void lwip_tx_test_poll(void)
{
    if (s_pcb == NULL) { return; }

    const uint32_t now = sys_now();
    if ((int32_t)(now - s_next_ms) < 0) { return; }   /* not time yet                          */

    if (!netif_ready()) {                             /* no link or no IP yet: check again soon */
        g_waiting++;
        s_next_ms = now + 500u;
        return;
    }
    s_next_ms = now + SEND_PERIOD_MS;

    char msg[48];
    const int len = snprintf(msg, sizeof msg, "hello from STM32 #%lu\n", (unsigned long)s_count);

    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, (u16_t)len, PBUF_RAM);   /* room for the headers */
    if (p == NULL) { g_tx_err++; g_last_err = ERR_MEM; return; }

    err_t err = pbuf_take(p, msg, (u16_t)len);        /* copy our bytes into the pbuf          */
    if (err == ERR_OK) {
        err = udp_sendto(s_pcb, p, &s_dst, DEST_PORT);   /* ports are in normal (host) order    */
    }
    pbuf_free(p);                                     /* always release our hold               */

    if (err == ERR_OK) { g_tx_ok++; }
    else               { g_tx_err++; g_last_err = err; }
    s_count++;
}
