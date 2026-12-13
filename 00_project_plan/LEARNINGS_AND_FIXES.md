# Silicon Bugs Hit & Engineering Fixes Log

1. **ETH RMII Pin Collisions:** Relocated UART, SPI, CAN, and I2C off `PA2/PA7/PB13` onto `USART3 (PD8/PD9)`, `SPI3 (PC10/11/12)`, `CAN1 (PD0/PD1)`, `I2C1 (PB6/PB7)`.
2. **STM32F4 Discovery Onboard Chips:** Driving `PE3 = HIGH` (LIS3DSH accel CS) and `PD4 = LOW` (CS43L22 audio RST) prevents interference on `PA7` and `PC10/12`.
3. **FreeRTOS + lwIP Stability:** Increased `TOTAL_HEAP_SIZE` to `32768`, moved HAL timebase from `SysTick` to `TIM6`, and kept all `FromISR` NVIC priorities `>= 5`.
4. **CRC32 Mismatch:** STM32F407 hardware CRC uses MPEG-2 polynomial while Python `zlib.crc32` uses IEEE 802.3 (`0xEDB88320`); implemented matching IEEE CRC32 in C.
5. **SN65HVD230 Hardware:** Verified onboard `121` (120 Ω) termination gives exact `60 Ω` across 2 nodes without extra resistors; `103` (10 kΩ) on `Rs` sets 15 V/µs slope control.
