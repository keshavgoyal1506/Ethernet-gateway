#include "can_driver.h"
#include "main.h"
#include <stddef.h>
#include <string.h>

#define TX_RING_SIZE 32U
#define TX_RING_MASK  (TX_RING_SIZE - 1U)

typedef struct {
  uint32_t id;
  uint8_t data[8];
  uint8_t dlc;
  bool ext;
  bool rtr;
} tx_frame_t;

static CAN_HandleTypeDef hcan1; // extern if kept in main.c
static can_stats_t stats;
static tx_frame_t tx_ring[TX_RING_SIZE];
static uint32_t tx_head, tx_tail, last_diag_ms;
static uint8_t rx_pkt[CAN_PKT_LEN] __attribute__((aligned(4)));

static bool filter_init(void)
{
    CAN_FilterTypeDef f = {0};

    f.FilterBank           = 0U;
    f.FilterMode           = CAN_FILTERMODE_IDMASK;
    f.FilterScale          = CAN_FILTERSCALE_32BIT;
    f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    f.FilterIdHigh         = 0x200U << 5;
    f.FilterIdLow          = 0U;
    f.FilterMaskIdHigh     = 0x700U << 5;
    f.FilterMaskIdLow      = CAN_ID_EXT;   /* add | CAN_RTR_REMOTE to block RTR too */
    f.FilterActivation     = ENABLE;
    f.SlaveStartFilterBank = 14U;
    if (HAL_CAN_ConfigFilter(&hcan1, &f) != HAL_OK) return false;

    f.FilterBank           = 1U;
    f.FilterFIFOAssignment = CAN_FILTER_FIFO1;
    f.FilterIdHigh         = 0x300U << 5;
    f.FilterMaskIdHigh     = 0x700U << 5;
    return (HAL_CAN_ConfigFilter(&hcan1, &f) == HAL_OK);
}


bool can_init(bool loopback)
{
  if (hcan1.Instance == CAN1) {
   (void)HAL_CAN_Stop(&hcan1);
    (void)HAL_CAN_DeInit(&hcan1);
  }

   memset(&hcan1, 0, sizeof(hcan1));
   hcan1.Instance = CAN1;
   hcan1.Init.Prescaler = 4U; // 42MHz / (4*21) = 500k
   hcan1.Init.Mode = loopback ? CAN_MODE_LOOPBACK : CAN_MODE_NORMAL;
   hcan1.Init.SyncJumpWidth = CAN_SJW_4TQ;
   hcan1.Init.TimeSeg1 = CAN_BS1_16TQ; // ~81% sp
   hcan1.Init.TimeSeg2 = CAN_BS2_4TQ;
   hcan1.Init.TimeTriggeredMode = DISABLE; // ES0182
   hcan1.Init.AutoBusOff = ENABLE;
   hcan1.Init.AutoWakeUp = ENABLE;
   hcan1.Init.AutoRetransmission = ENABLE;
   hcan1.Init.ReceiveFifoLocked = ENABLE;
     hcan1.Init.TransmitFifoPriority = ENABLE;

  if (HAL_CAN_Init(&hcan1) != HAL_OK)
     return false;
  if (!loopback) CAN1->MCR &= ~CAN_MCR_DBF;

  memset(&stats, 0, sizeof(stats));
  tx_head = 0U;
  tx_tail = 0U;
  last_diag_ms = HAL_GetTick();

 if (!filter_init()) return false;
   return (HAL_CAN_Start(&hcan1) == HAL_OK);
}

static void tx_pump(void)
{
  uint8_t n = 0U;

  while ((tx_head != tx_tail) && (n < 3U) &&
      (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) > 0U)) {
  const tx_frame_t *f = &tx_ring[tx_tail & TX_RING_MASK];
    CAN_TxHeaderTypeDef hdr = {0};
   uint32_t mb = 0U;
      uint8_t buf[8] = {0};

   hdr.IDE = f->ext ? CAN_ID_EXT : CAN_ID_STD;
  if (f->ext)
     hdr.ExtId = f->id;
   else hdr.StdId = f->id;

    hdr.RTR = f->rtr ? CAN_RTR_REMOTE : CAN_RTR_DATA;
    hdr.DLC = f->dlc;
  if (!f->rtr) memcpy(buf, f->data, f->dlc);

   if (HAL_CAN_AddTxMessage(&hcan1, &hdr, buf, &mb) != HAL_OK) {
      stats.tx_err++;
    break;
   }
  tx_tail++;
  stats.tx_ok++;
  n++;
 }
}

bool can_tx(uint32_t id, bool ext, bool rtr, const uint8_t *data, uint8_t dlc)
{
  if (dlc > 8U) return false;
  if (!rtr && (dlc > 0U) && (data == NULL))
   return false;
  if (ext ? (id > 0x1FFFFFFFUL) : (id > 0x7FFU)) return false;

 if ((tx_head - tx_tail) >= TX_RING_SIZE) {
    stats.tx_drop++;
    return false;
 }

  tx_frame_t *slot = &tx_ring[tx_head & TX_RING_MASK];
  slot->id = id;
  slot->dlc = dlc;
  slot->ext = ext;
  slot->rtr = rtr;
  memset(slot->data, 0, sizeof(slot->data));
 if (!rtr && (dlc > 0U)) memcpy(slot->data, data, dlc);

  tx_head++;
 tx_pump();
  return true;
}

static chn_rx_msg can_poll(void)
{
  chn_rx_msg msg = { CHANNEL_ID_CAN, NULL, 0U };
  uint32_t fifo;

  if (HAL_CAN_GetRxFifoFillLevel(&hcan1, CAN_RX_FIFO0) > 0U) {
     fifo = CAN_RX_FIFO0;
  } else if (HAL_CAN_GetRxFifoFillLevel(&hcan1, CAN_RX_FIFO1) > 0U) {
   fifo = CAN_RX_FIFO1;
 } else {
      return msg;
 }

  CAN_RxHeaderTypeDef hdr = {0};
  uint8_t raw[8] = {0};
  if (HAL_CAN_GetRxMessage(&hcan1, fifo, &hdr, raw) != HAL_OK) return msg;

  bool ext = (hdr.IDE == CAN_ID_EXT);
  bool rtr = (hdr.RTR == CAN_RTR_REMOTE);
  uint32_t id = ext ? hdr.ExtId : hdr.StdId;
  uint16_t ts = (uint16_t)HAL_GetTick(); // swap for TIM2->CNT if 1us needed
  uint8_t dlc = (hdr.DLC > 8U) ? 8U : (uint8_t)hdr.DLC;
  uint8_t flags = 0U;

  if (ext) flags |= CAN_FLAG_IDE;
   if (rtr)
     flags |= CAN_FLAG_RTR;
  if ((CAN1->ESR & CAN_ESR_BOFF) != 0U) flags |= CAN_FLAG_ERR;

  rx_pkt[0] = (uint8_t)id;
  rx_pkt[1] = (uint8_t)(id >> 8);
  rx_pkt[2] = (uint8_t)(id >> 16);
  rx_pkt[3] = (uint8_t)(id >> 24);
  rx_pkt[4] = (uint8_t)ts;
  rx_pkt[5] = (uint8_t)(ts >> 8);
  rx_pkt[6] = flags;
  rx_pkt[7] = dlc;

 memset(&rx_pkt[8], 0, 8U);
   if (!rtr && (dlc > 0U)) memcpy(&rx_pkt[8], raw, dlc);

  if (fifo == CAN_RX_FIFO0) {
    stats.rx_fifo0++;
    stats.last_id_f0 = id;
   } else {
    stats.rx_fifo1++;
    stats.last_id_f1 = id;
   }
 msg.data = rx_pkt;
 msg.len = CAN_PKT_LEN;
 return msg;
}

void can_service(void)
{
  static bool prev_boff;

  tx_pump();

  uint32_t now = HAL_GetTick();
  if ((now - last_diag_ms) < 10U) return;
  last_diag_ms = now;

  uint32_t esr = CAN1->ESR;
  bool boff = ((esr & CAN_ESR_BOFF) != 0U);
  stats.rec = (uint8_t)((esr & CAN_ESR_REC_Msk) >> CAN_ESR_REC_Pos);
  stats.tec = (uint8_t)((esr & CAN_ESR_TEC_Msk) >> CAN_ESR_TEC_Pos);
  stats.lec = (uint8_t)((esr & CAN_ESR_LEC_Msk) >> CAN_ESR_LEC_Pos);

 if (boff && !prev_boff) stats.bus_off++;
   prev_boff = boff;

  // rc_w1 - write '=' directly, not '|='
 if ((CAN1->RF0R & CAN_RF0R_FOVR0) != 0U) {
   stats.rx_ovr++;
   CAN1->RF0R = CAN_RF0R_FOVR0;
 }
   if ((CAN1->RF1R & CAN_RF1R_FOVR1) != 0U) {
    stats.rx_ovr++;
    CAN1->RF1R = CAN_RF1R_FOVR1;
  }
}

const can_stats_t *can_get_stats(void)
{
 return &stats;
}

const chn_driver_t can_driver = { .poll = can_poll };
