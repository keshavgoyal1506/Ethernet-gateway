#ifndef GATEWAY_PROTOCOL_H
#define GATEWAY_PROTOCOL_H

#include <stdint.h>

/* Bus Source IDs (Used by STM32 & Raspberry Pi Python Decoder) */
#define BUS_UART              1U
#define BUS_I2C               2U
#define BUS_SPI               3U
#define BUS_CAN               4U

/* Batching & Network Settings */
#define UDP_MAGIC_HEADER      0xAA55U
#define BATCH_MAX_RECORDS     20U       /* Max records packed into 1 UDP packet */
#define BATCH_FLUSH_MS        5U        /* Max wait time before flushing batch  */
#define CAN_VIP_URGENT_ID     0x050U    /* Urgent CAN ID bypasses 5ms wait!     */

#define RPI_IP_ADDR           "192.168.1.20"
#define RPI_UDP_PORT          5005U

#pragma pack(push, 1) /* Disables compiler padding so C and Python match byte-for-byte */

/* Universal 24-Byte Record (Standard shipping box for ALL 4 interfaces) */
typedef struct {
    uint32_t timestamp_us;  /* Offset 0  (4B): Microsecond arrival time from TIM2->CNT */
    uint16_t signal_id;     /* Offset 4  (2B): CAN StdId, I2C 7-bit Addr, or Sensor ID */
    uint8_t  source_bus;    /* Offset 6  (1B): 1=UART, 2=I2C, 3=SPI, 4=CAN             */
    uint8_t  payload_len;   /* Offset 7  (1B): Valid data bytes in payload[] (1..16)   */
    uint8_t  payload[16];   /* Offset 8  (16B): Raw sensor bytes (unused = 0x00)       */
} GatewayRecord_t;          /* Total = 24 Bytes */

/* Universal 496-Byte UDP Frame (Fits cleanly inside 1500B Ethernet MTU) */
typedef struct {
    uint16_t        magic_header;                 /* 0xAA55 sync word            */
    uint16_t        record_count;                 /* 1..20 valid records inside  */
    uint32_t        sequence_num;                 /* Detects dropped UDP packets */
    uint32_t        tx_time_us;                   /* TIM2->CNT right before TX   */
    GatewayRecord_t records[BATCH_MAX_RECORDS];   /* 20 x 24B = 480 Bytes        */
    uint32_t        crc32;                        /* IEEE 802.3 CRC32 checksum   */
} UDP_BatchFrame_t;                               /* Total = 496 Bytes */

#pragma pack(pop)

#endif /* GATEWAY_PROTOCOL_H */