# Phase 1 Verification & Bench Measurements (Dec 13 – Dec 19)

## 1. Power & Electrical Measurements
| Metric | Expected | Measured | Tool |
| :--- | :--- | :--- | :--- |
| Input Supply Voltage | `5.00 V` | `___ V` | Multimeter |
| Regulated 3.3V Rail | `3.30 V` | `___ V` | Multimeter |
| Total Gateway Current (Idle / Streaming) | `< 250 mA` | `___ mA / ___ mA` | USB Meter / Ammeter |
| Total Gateway Power | `< 1.25 W` | `___ mW` | `V * I` |
| CAN Bus Termination (Power OFF) | `60.0 Ω` | `60.0 Ω` | Multimeter |
| CAN Differential Voltage (Dominant) | `1.5–3.0 V` | `___ V` | Scope / Multimeter |

## 2. Per-Bus Captures Checklist (Upload 3 PNGs per folder)
| Bus | Required Files in `results/<bus>/` | Measured Rate | Status |
| :--- | :--- | :--- | :--- |
| **CAN1** | `can_waveform.png`, `can_buffer_debug.png`, `can_rpi_live.png` | 100 Hz + 10 Hz + VIP | `[ ]` |
| **UART3** | `uart_waveform.png`, `uart_buffer_debug.png`, `uart_rpi_live.png` | 115200 bps | `[ ]` |
| **SPI3** | `spi_waveform.png`, `spi_buffer_debug.png`, `spi_rpi_live.png` | 200 Hz | `[ ]` |
| **I2C1** | `i2c_waveform.png`, `i2c_buffer_debug.png`, `i2c_fault_unplug.png` | 20 Hz | `[ ]` |
| **ETH/UDP** | `ping_rtt.png`, `rpi_live_100k.png`, CSV dump in `logs/` | 200 UDP pkts/s | `[ ]` |

## 3. Phase 1 HAL ISR Baseline (To Beat in Phase 2 CMSIS)
* `CAN1_RX0` HAL ISR time: `___ µs`
* `USART3` Idle DMA HAL ISR time: `___ µs`
* `SPI3` DMA RX HAL ISR time: `___ µs`
* Normal UDP batch max delay: `4,156 µs` | VIP CAN (`0x050`) delay: `___ µs`
