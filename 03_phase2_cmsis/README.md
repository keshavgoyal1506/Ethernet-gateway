# Phase 2 — Custom Bare-Metal CMSIS Drivers (Dec 20 – Jan 10)
* Replace HAL internals in `gw_can.c`, `gw_uart.c`, `gw_spi.c`, `gw_i2c.c`, and `gw_core.c` with direct CMSIS register drivers while keeping `.h` APIs and `main.c` unchanged.
* Deliverable: Side-by-side Phase 1 (HAL) vs Phase 2 (CMSIS) Logic Analyzer ISR latency comparison + persistent Linux host data storage.
