/* ============================================================================
 * REFERENCE CODE ONLY — STM32F407VGT6 Universal Ethernet Gateway
 * Paste each section into the matching USER CODE block of CubeMX's Core/Src/main.c
 * ============================================================================ */

/* ===================== 1. USER CODE BEGIN Includes ===================== */
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "lwip.h"
#include "lwip/sockets.h"
#include "gateway_protocol.h"
/* ===================== USER CODE END Includes ========================== */


/* ===================== 2. USER CODE BEGIN PV =========================== */
/* Common FreeRTOS Queue: All 4 inputs push here -> Packetizer reads here */
QueueHandle_t g_RecordQueue = NULL;

/* DMA buffers MUST be global in SRAM1 (never local variables on a stack!) */
static uint8_t uart3_rx_buf[16];
static uint8_t spi3_tx_cmd[6] = { 0x80 | 0x3B, 0, 0, 0, 0, 0 };
static uint8_t spi3_rx_buf[6];

/* Live Debug Counters (Inspect in STM32CubeIDE Live Expressions) */
volatile uint32_t dbg_can_cnt  = 0;
volatile uint32_t dbg_uart_cnt = 0;
volatile uint32_t dbg_spi_cnt  = 0;
volatile uint32_t dbg_i2c_cnt  = 0;
volatile uint32_t dbg_udp_sent = 0;
volatile uint32_t dbg_q_drops  = 0;
/* ===================== USER CODE END PV ================================ */


/* ===================== 3. USER CODE BEGIN PFP ========================== */
static void     CAN_Gateway_Start(void);
static void     UART_Gateway_Start(void);
static uint32_t Calc_IEEE_CRC32(const uint8_t *data, uint32_t len);
static void     Task_SPI_Trigger(void *arg);
static void     Task_I2C_Poller(void *arg);
/* ===================== USER CODE END PFP =============================== */


/* ===================== 4. USER CODE BEGIN 0 ============================ */

/* Standard IEEE 802.3 CRC32 — matches Python's zlib.crc32() bit-for-bit */
static uint32_t Calc_IEEE_CRC32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFU;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8U; b++) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
        }
    }
    return ~crc;
}

/* Configure CAN1 Filter Bank 0 to accept ALL Standard IDs -> RX FIFO 0 IRQ */
static void CAN_Gateway_Start(void)
{
    CAN_FilterTypeDef filter = {0};
    filter.FilterBank           = 0;
    filter.FilterMode           = CAN_FILTERMODE_IDMASK;
    filter.FilterScale          = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh         = 0x0000U;
    filter.FilterIdLow          = 0x0000U;
    filter.FilterMaskIdHigh     = 0x0000U; /* Mask 0 = Accept ALL CAN IDs */
    filter.FilterMaskIdLow      = 0x0000U;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation     = ENABLE;
    filter.SlaveStartFilterBank = 14;

    HAL_CAN_ConfigFilter(&hcan1, &filter);
    HAL_CAN_Start(&hcan1);
    HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
}

/* Arm UART3 DMA + Idle-Line Interrupt (interrupts CPU once per message) */
static void UART_Gateway_Start(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, uart3_rx_buf, sizeof(uart3_rx_buf));
    /* Disable Half-Transfer IRQ so callback fires ONLY on IDLE or full 16B */
    __HAL_DMA_DISABLE_IT(huart3.hdmarx, DMA_IT_HT);
}

/* FreeRTOS Task: Triggers non-blocking SPI3 DMA every 5 ms (200 Hz) */
static void Task_SPI_Trigger(void *arg)
{
    (void)arg;
    for (;;) {
        HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_RESET); /* CS LOW */
        if (HAL_SPI_TransmitReceive_DMA(&hspi3, spi3_tx_cmd, spi3_rx_buf, sizeof(spi3_rx_buf)) != HAL_OK) {
            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

/* FreeRTOS Task: Polls I2C1 every 50 ms (20 Hz) with 5 ms fault-isolation timeout */
#define I2C_SENSOR_ADDR   (0x68U << 1) /* Example: MPU6050 */
#define I2C_SENSOR_REG    0x3BU

static void Task_I2C_Poller(void *arg)
{
    (void)arg;
    uint8_t i2c_buf[6];

    for (;;) {
        if (HAL_I2C_Mem_Read(&hi2c1, I2C_SENSOR_ADDR, I2C_SENSOR_REG,
                             I2C_MEMADD_SIZE_8BIT, i2c_buf, 6, 5) == HAL_OK)
        {
            GatewayRecord_t rec = {0};
            rec.timestamp_us = TIM2->CNT;
            rec.signal_id    = 0x68U;
            rec.source_bus   = BUS_I2C;
            rec.payload_len  = 6;
            memcpy(rec.payload, i2c_buf, 6);

            if (xQueueSend(g_RecordQueue, &rec, 0) == pdPASS) {
                dbg_i2c_cnt++;
            } else {
                dbg_q_drops++;
            }
        } else {
            /* If sensor is unplugged or stretches clock, reset I2C without freezing gateway */
            HAL_I2C_DeInit(&hi2c1);
            HAL_I2C_Init(&hi2c1);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
/* ===================== USER CODE END 0 ================================= */


/* ===================== 5. Inside main(): USER CODE BEGIN 2 ============= */
/* Runs ONCE before osKernelStart()! Create queue BEFORE enabling IRQs! */
HAL_TIM_Base_Start(&htim2);
g_RecordQueue = xQueueCreate(128, sizeof(GatewayRecord_t));

xTaskCreate(Task_SPI_Trigger, "SPI_Trig", 256, NULL, osPriorityNormal,      NULL);
xTaskCreate(Task_I2C_Poller,  "I2C_Poll", 256, NULL, osPriorityBelowNormal, NULL);

CAN_Gateway_Start();
UART_Gateway_Start();
/* ===================== USER CODE END 2 ================================= */


/* ===================== 6. Inside StartDefaultTask() ==================== */
void StartDefaultTask(void *argument)
{
    /* Hardware reset pulse for LAN8720 PHY before lwIP initializes */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_2, GPIO_PIN_RESET);
    osDelay(50);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_2, GPIO_PIN_SET);
    osDelay(50);

    MX_LWIP_Init();

    /* USER CODE BEGIN 5 */
    vTaskPrioritySet(NULL, osPriorityAboveNormal);

    int udp_sock = lwip_socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in rpi_addr = {0};
    rpi_addr.sin_family      = AF_INET;
    rpi_addr.sin_port        = htons(RPI_UDP_PORT);
    rpi_addr.sin_addr.s_addr = inet_addr(RPI_IP_ADDR);

    static UDP_BatchFrame_t batch;
    GatewayRecord_t rec;
    uint32_t seq_counter = 0;

    for (;;) {
        memset(&batch, 0, sizeof(batch));
        batch.magic_header = UDP_MAGIC_HEADER;

        if (xQueueReceive(g_RecordQueue, &rec, pdMS_TO_TICKS(10)) == pdPASS) {
            batch.records[batch.record_count++] = rec;
            TickType_t start_tick = xTaskGetTickCount();
            uint8_t is_urgent = (rec.source_bus == BUS_CAN && rec.signal_id == CAN_VIP_URGENT_ID);

            /* Batch up to 20 records or flush after 5 ms (VIP CAN flushes immediately!) */
            while (!is_urgent && (batch.record_count < BATCH_MAX_RECORDS)) {
                TickType_t elapsed = xTaskGetTickCount() - start_tick;
                if (elapsed >= pdMS_TO_TICKS(BATCH_FLUSH_MS)) {
                    break;
                }
                if (xQueueReceive(g_RecordQueue, &rec, pdMS_TO_TICKS(BATCH_FLUSH_MS) - elapsed) == pdPASS) {
                    batch.records[batch.record_count++] = rec;
                    if (rec.source_bus == BUS_CAN && rec.signal_id == CAN_VIP_URGENT_ID) {
                        break;
                    }
                } else {
                    break;
                }
            }

            batch.sequence_num = seq_counter++;
            batch.tx_time_us   = TIM2->CNT;
            batch.crc32        = Calc_IEEE_CRC32((const uint8_t *)&batch, sizeof(UDP_BatchFrame_t) - 4U);

            if (udp_sock >= 0) {
                lwip_sendto(udp_sock, &batch, sizeof(UDP_BatchFrame_t), 0,
                            (struct sockaddr *)&rpi_addr, sizeof(rpi_addr));
                dbg_udp_sent++;
                HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
            }
        }
    }
    /* USER CODE END 5 */
}


/* ===================== 7. USER CODE BEGIN 4 (Hardware ISRs) ============ */

/* ISR 1: Classic CAN 500 kbps Frame Arrived */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    uint32_t ts = TIM2->CNT; /* Stamp arrival time FIRST! */
    CAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
        GatewayRecord_t rec = {0};
        rec.timestamp_us = ts;
        rec.signal_id    = (uint16_t)rxHeader.StdId;
        rec.source_bus   = BUS_CAN;
        rec.payload_len  = (rxHeader.DLC > 8U) ? 8U : (uint8_t)rxHeader.DLC;
        memcpy(rec.payload, rxData, rec.payload_len);

        BaseType_t woken = pdFALSE;
        if (xQueueSendFromISR(g_RecordQueue, &rec, &woken) == pdPASS) {
            dbg_can_cnt++;
        } else {
            dbg_q_drops++;
        }
        portYIELD_FROM_ISR(woken);
    }
}

/* ISR 2: UART3 DMA + Idle-Line Burst Completed */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART3 && Size > 0U) {
        uint32_t ts = TIM2->CNT;
        GatewayRecord_t rec = {0};
        rec.timestamp_us = ts;
        rec.signal_id    = 0x01U;
        rec.source_bus   = BUS_UART;
        rec.payload_len  = (Size > 16U) ? 16U : (uint8_t)Size;
        memcpy(rec.payload, uart3_rx_buf, rec.payload_len);

        UART_Gateway_Start(); /* Re-arm DMA immediately */

        BaseType_t woken = pdFALSE;
        if (xQueueSendFromISR(g_RecordQueue, &rec, &woken) == pdPASS) {
            dbg_uart_cnt++;
        } else {
            dbg_q_drops++;
        }
        portYIELD_FROM_ISR(woken);
    }
}

/* ISR 3: SPI3 Master DMA Completed */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI3) {
        uint32_t ts = TIM2->CNT;
        HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET); /* CS HIGH */

        GatewayRecord_t rec = {0};
        rec.timestamp_us = ts;
        rec.signal_id    = 0x01U;
        rec.source_bus   = BUS_SPI;
        rec.payload_len  = sizeof(spi3_rx_buf);
        memcpy(rec.payload, spi3_rx_buf, sizeof(spi3_rx_buf));

        BaseType_t woken = pdFALSE;
        if (xQueueSendFromISR(g_RecordQueue, &rec, &woken) == pdPASS) {
            dbg_spi_cnt++;
        } else {
            dbg_q_drops++;
        }
        portYIELD_FROM_ISR(woken);
    }
}
/* ===================== USER CODE END 4 ================================= */