# Reference Prototype — SDV Universal Ethernet Gateway

> **NOTE FOR TEAMMATES:** This folder contains **verified, working reference code ONLY** (tested live: STM32F407 + ESP32 500 kbps CAN + LAN8720 Ethernet + Raspberry Pi 4 — 95,000+ UDP packets, 0 CRC errors).
> Use this code to understand the pinout, CubeMX settings, packet structures, and end-to-end flow before building your modular **Phase 1** drivers.

---

## 1. End-to-End Architecture Flow
```text
[ESP32 CAN 500kbps] ──► bxCAN RX FIFO0 IRQ  ─┐
[UART Node 115200 ] ──► UART3 DMA + IDLE IRQ ├──► TIM2 (1µs) ──► FreeRTOS Queue (128x24B)
[SPI Sensor 200Hz ] ──► SPI3 Master DMA IRQ  │                          │
[I2C Sensor  20Hz ] ──► I2C1 Poll Task (50ms)┘                          ▼
                                                          Packetizer (5ms / 20 recs / VIP 0x050)
                                                                        │
                                                                        ▼
[Raspberry Pi 4: 192.168.1.20:5005] ◄── 100Mbps UDP ◄── lwIP + LAN8720 (192.168.1.10)