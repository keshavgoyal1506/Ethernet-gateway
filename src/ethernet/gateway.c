#include "gateway.h"
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#include "gw_packet.h"
#include "gw_udp.h"

/* Millisecond clock. On the STM32 this is HAL_GetTick(); the PC test overrides it. */
#ifndef GW_NOW_MS
#include "stm32f4xx_hal.h"
#define GW_NOW_MS()  HAL_GetTick()
#endif

#define GW_ERR_NOT_READY  (-100)

_Static_assert((int)CHANNEL_ID_UART == 0 && (int)CHANNEL_ID_CAN == (int)GW_NUM_CHANNELS - 1,
               "chn_id_t changed: update GW_NUM_CHANNELS and the packet spec");

gateway_stats_t g_gw_stats;

static const chn_driver_t *s_drv[GW_NUM_CHANNELS];
static uint32_t   s_ndrv;
static gw_batch_t s_batch;                 /* the datagram being filled                    */
static uint32_t   s_deadline_ms;           /* when the open batch must be sent             */
static uint32_t   s_dgram_seq;             /* datagram sequence number                     */
static uint16_t   s_rec_seq[GW_NUM_CHANNELS];   /* per-channel record sequence numbers     */

void gateway_init(const chn_driver_t *const drivers[], uint32_t count)
{
    memset(&g_gw_stats, 0, sizeof g_gw_stats);
    memset(s_rec_seq, 0, sizeof s_rec_seq);
    s_dgram_seq = 0u;
    s_ndrv = 0u;
    gw_batch_init(&s_batch);

    for (uint32_t i = 0u; i < count && s_ndrv < GW_NUM_CHANNELS; i++) {
        if (drivers[i] != NULL && drivers[i]->poll != NULL) {
            s_drv[s_ndrv++] = drivers[i];
        }
    }
}

/* Send the open batch (if any). On any failure the batch is dropped and counted. */
static void flush(void)
{
    if (s_batch.count == 0u) { return; }

    const uint32_t n_rec = s_batch.count;
    const uint16_t n = gw_batch_finish(&s_batch, s_dgram_seq++, GW_NOW_MS(), g_gw_stats.dropped);

    /* Check readiness first: it avoids a blocking transmit attempt while the link is down. */
    const int rc = gw_udp_ready() ? gw_udp_send(s_batch.buf, n) : GW_ERR_NOT_READY;

    if (rc == 0) {
        g_gw_stats.datagrams_ok++;
    } else {
        g_gw_stats.datagrams_err++;
        g_gw_stats.last_err = rc;
        if (rc == GW_ERR_NOT_READY) { g_gw_stats.drop_not_ready  += n_rec; }
        else                        { g_gw_stats.drop_send_fail  += n_rec; }
        g_gw_stats.dropped += n_rec;
    }
    gw_batch_init(&s_batch);
}

static void handle_msg(const chn_rx_msg *m, uint32_t now, bool ready)
{
    if ((unsigned)m->channel >= GW_NUM_CHANNELS) { g_gw_stats.bad_channel++; return; }
    const uint32_t ch = (uint32_t)m->channel;

    g_gw_stats.polled[ch]++;
    const uint16_t seq = s_rec_seq[ch]++;   /* numbered BEFORE any drop, so a drop leaves a gap */

    if (m->len > GW_MAX_PAYLOAD) {          /* never truncate silently */
        g_gw_stats.drop_oversize++;
        g_gw_stats.dropped++;
        return;
    }
    if (!ready) {                           /* link down: drain the driver, drop, count */
        g_gw_stats.drop_not_ready++;
        g_gw_stats.dropped++;
        return;
    }

    gw_item_t it;                           /* COPY now: the driver's pointer expires at its next poll */
    it.t_ms = now;
    it.seq  = seq;
    it.src  = (uint8_t)ch;
    it.len  = (uint8_t)m->len;
    memcpy(it.data, m->data, m->len);

    if (!gw_batch_add(&s_batch, &it)) {     /* does not fit: send what we have, start a new datagram */
        flush();
        if (!gw_batch_add(&s_batch, &it)) { /* cannot happen for a valid item; count it if it does */
            g_gw_stats.drop_send_fail++;
            g_gw_stats.dropped++;
            return;
        }
    }
    if (s_batch.count == 1u) { s_deadline_ms = now + GW_BATCH_TIMEOUT_MS; }
}

void gateway_poll(void)
{
    const uint32_t now   = GW_NOW_MS();
    const bool     ready = gw_udp_ready();

    for (uint32_t i = 0u; i < s_ndrv; i++) {
        for (uint32_t k = 0u; k < GW_POLL_BURST; k++) {      /* bounded: no channel can hog a pass */
            const chn_rx_msg m = s_drv[i]->poll();
            if (m.len == 0u || m.data == NULL) { break; }    /* nothing more from this driver      */
            handle_msg(&m, now, ready);
        }
    }

    if (s_batch.count > 0u && (int32_t)(now - s_deadline_ms) >= 0) {
        flush();                                             /* batch is old enough: send it       */
    }
}
