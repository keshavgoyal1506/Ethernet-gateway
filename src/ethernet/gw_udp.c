#include "gw_udp.h"

#include "lwip.h"              /* CubeMX file: declares  extern struct netif gnetif;  */
#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

#define GW_NETIF  (&gnetif)    /* CubeMX names the interface "gnetif"                  */

static struct udp_pcb *s_pcb;
static ip_addr_t       s_dst;

int gw_udp_init(void)
{
    IP4_ADDR(&s_dst, GW_DEST_IP_A, GW_DEST_IP_B, GW_DEST_IP_C, GW_DEST_IP_D);

    s_pcb = udp_new();                                   /* NULL = out of memory              */
    if (s_pcb == NULL) { return (int)ERR_MEM; }

    const err_t err = udp_bind(s_pcb, IP_ADDR_ANY, GW_SRC_PORT);
    if (err != ERR_OK) {                                 /* e.g. ERR_USE: port already taken  */
        udp_remove(s_pcb);
        s_pcb = NULL;
        return (int)err;
    }
    return 0;
}

bool gw_udp_ready(void)
{
    return (s_pcb != NULL) &&
           netif_is_up(GW_NETIF) &&
           netif_is_link_up(GW_NETIF) &&
           !ip4_addr_isany_val(*netif_ip4_addr(GW_NETIF));
}

int gw_udp_send(const uint8_t *data, uint16_t len)
{
    if (s_pcb == NULL) { return (int)ERR_ARG; }

    /* PBUF_RAM = one contiguous buffer with room reserved for the UDP/IP/Ethernet headers. */
    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
    if (p == NULL) { return (int)ERR_MEM; }

    err_t err = pbuf_take(p, data, len);                 /* copy our bytes into the pbuf      */
    if (err == ERR_OK) {
        err = udp_sendto(s_pcb, p, &s_dst, GW_DEST_PORT);   /* ports in normal (host) order   */
    }
    pbuf_free(p);                                        /* always release our hold           */
    return (int)err;
}
