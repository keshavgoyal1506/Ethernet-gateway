# Project Plan, Timeline & Team Ownership

## 1. Master Schedule
| Phase | Dates | Scope | Exit Criteria |
| :--- | :--- | :--- | :--- |
| **Phase 1: Modular HAL** | **Dec 13 – Dec 19** | All 4 interfaces (HAL) + RTOS/lwIP merged into single `main.c` + Linux decoder | All 4 buses live, 0 CRC errs, LA + buffer + power report in `02_phase1_hal/results/` |
| **Phase 2: Custom CMSIS** | **Dec 20 – Jan 10** | Swap `gw_*.c` HAL code to custom CMSIS register drivers (`.h` APIs unchanged) + host storage | Measured HAL vs CMSIS ISR latency (µs) on Logic Analyzer + stored logs |
| **Phase 3: AI & Recovery** | **Jan 19 – Jan 30** | Fault/anomaly detection on RPi/BeagleBone + bus recovery | Live fault injection triggers real-time alert without dropping healthy buses |
| **Phase 4: Custom PCB** | **Mar 15 – Apr 15** | 4-layer custom KiCad PCB (STM32F407 + LAN8720 + SN65HVD230 + power stage) | Schematics, PCB layout, assembled board photos, full 4-bus hardware bring-up |

## 2. Team Roles & Branch Map
Every teammate works on their own branch and edits **only** their own `.c/.h` and `results/<bus>/` folder:

| Role | Branch Name | Owned Files in `02_phase1_hal/` | Owned Results Folder |
| :--- | :--- | :--- | :--- |
| **CAN + Integration Lead** | `feat/p1-can` | `gw_can.c/.h`, `main.c`, `.ioc`, `nodes/esp32_can_ecu/` | `results/can/` |
| **UART Engineer** | `feat/p1-uart` | `gw_uart.c/.h`, `nodes/nucleo_uart_node/` | `results/uart/` |
| **SPI Engineer** | `feat/p1-spi` | `gw_spi.c/.h` | `results/spi/` |
| **I2C Engineer** | `feat/p1-i2c` | `gw_i2c.c/.h` | `results/i2c/` |
| **RTOS & lwIP Engineer** | `feat/p1-rtos-lwip` | `gw_core.c/.h`, `gw_config.h`, `gw_types.h` | `results/ethernet_host/` |
| **Linux Host Engineer** | `feat/p1-linux-host` | `host_linux/rpi_gateway_monitor.py` | `results/logs/` |

## 3. Git Rules for Every Teammate
1. Always pull before starting: `git pull origin main`
2. Create your branch: `git checkout -b feat/p1-<module>`
3. Never edit `.ioc` or another teammate's `gw_*.c` file.
4. Commit your `.c/.h` + 3 captures (LA waveform, CubeIDE buffer/stats shot, RPi live shot) + update `PHASE1_RESULTS.md`.
5. Push your branch (`git push -u origin feat/p1-<module>`) and open a Pull Request into `main`.
