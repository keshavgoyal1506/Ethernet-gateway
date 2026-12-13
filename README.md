# Universal SDV Zonal Ethernet Gateway (STM32F407 -> Linux Host)

An automotive Zonal Ethernet Gateway on **STM32F407VGT6** that collects **Classic CAN (500 kbps), UART, SPI, and I2C**, timestamps each arrival at **1 µs** (`TIM2`), batches records in **FreeRTOS**, and streams **IEEE CRC32-protected UDP packets** over **100BASE-TX Ethernet (LAN8720 + lwIP)** to a **Raspberry Pi 4 / BeagleBone** host.

## Repository Map
* [`00_project_plan/`](00_project_plan/PROJECT_PLAN.md) — 4-phase schedule, team roles, zero-conflict pinout, silicon fixes log
* [`01_reference_prototype/`](01_reference_prototype/) — Verified working baseline (`Universal_ETH_Gateway_STM_Tested.zip` + code + visual guides)
* [`02_phase1_hal/`](02_phase1_hal/) — **Phase 1 (Dec 13 – Dec 19):** Modular STM32 HAL drivers merged into single `main.c` + bench results
* [`03_phase2_cmsis/`](03_phase2_cmsis/) — **Phase 2 (Dec 20 – Jan 10):** Custom bare-metal CMSIS register drivers + HAL vs CMSIS benchmarks
* [`04_phase3_ai/`](04_phase3_ai/) — **Phase 3 (Jan 19 – Jan 30):** Edge-AI anomaly/fault detection & automated bus recovery
* [`05_phase4_pcb/`](05_phase4_pcb/) — **Phase 4 (Mar 15 – Apr 15):** Custom 4-layer KiCad PCB product & hardware bring-up

## Verified Baseline Proof
* **Sustained Stream:** `95,444+` UDP packets received on Raspberry Pi 4 (`0` CRC32 errors)
* **Deterministic Latency:** Normal batch `4.15 ms` (`< 5 ms` bound); VIP Urgent CAN (`0x050`) bypasses batch timer
* **Multi-Rate Verification:** Simultaneous `100 Hz` CAN Motor (`0x101`), `10 Hz` CAN BMS (`0x205`), and `200 Hz` SPI3 DMA confirmed at exact `10:1` and `2:1` ratios
* **Fault Isolation:** Unplugged I2C bus causes `0` drops on CAN, SPI, or Ethernet
