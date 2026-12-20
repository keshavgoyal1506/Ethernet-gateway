# Master Zero-Conflict Pinout (STM32F407VGT6)

> Do NOT use `USART2 (PA2/PA3)`, `SPI1 (PA7)`, or `SPI2 (PB13)` — they physically collide with Ethernet RMII.

| Subsystem | STM32F407 Pins | Connects To | Key Settings |
| :--- | :--- | :--- | :--- |
| **ETH (LAN8720)** | `PA1, PA2, PA7, PC1, PC4, PC5, PB11, PB12, PB13` | LAN8720 RMII (`< 8 cm` wires!) | Static IP `192.168.1.10`, PHY `LAN8742` |
| **ETH Reset** | `PE2` (GPIO Out) | LAN8720 `nRST` | 50 ms LOW pulse before `MX_LWIP_Init()` |
| **CAN1** | `PD0` (RX), `PD1` (TX) | `SN65HVD230` (`RX->RX`, `TX->TX`) | 500 kbps (`PSC=6, BS1=11, BS2=2`), `60 Ω` bus |
| **USART3** | `PD8` (TX), `PD9` (RX) | UART Node `TX -> PD9` | 115200 8N1, DMA1 Stream 1 (Normal) + IDLE |
| **SPI3** | `PC10`(SCK), `PC11`(MISO), `PC12`(MOSI), `PE4`(CS) | SPI Sensor | 2.6 MHz Master, DMA1 Stream 0/5, 200 Hz |
| **I2C1** | `PB6` (SCL), `PB7` (SDA) | I2C Sensor (+ 4.7kΩ pull-ups) | 100 kHz, 5 ms timeout + auto DeInit/Init |
| **Status LED** | `PD12` (GPIO Out) | Onboard Green LED | Toggles on UDP packet TX |
| **Discovery Only**| `PE3` (HIGH), `PD4` (LOW) | Onboard Accel CS / Audio RST | Frees `PA7` (ETH) and `PC10/12` (SPI3) |

**ESP32 CAN Node:** `GPIO 21 -> VP230 TX`, `GPIO 22 -> VP230 RX`, `3.3V/GND` + **Common GND** across all boards.
**Raspberry Pi 4 / BeagleBone:** Direct CAT6 to LAN8720, static `eth0` IP **`192.168.1.20/24`**, UDP Port **`5005`**.
