<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/1706729f-5a22-4b54-b951-55c1dcdf1855" />
Reference notes for CAN 2.0 using STM32F407 (bxCAN) and SN65HVD230 communicating with ESP32 (TWAI) nodes on a physical bus.

## Wiring and physical layer

CAN uses two twisted wires: CAN_H and CAN_L. The receiver ignores voltage to GND and reads only the difference:

  V_diff = CAN_H - CAN_L
  V_cm   = (CAN_H + CAN_L) / 2

External noise couples onto both wires nearly equally, so subtraction cancels it out. Both pins still have to stay inside the transceiver's local common-mode range (-2 V to +7 V on SN65HVD230). If ground offset pushes V_cm outside that range, the receiver clips and gives bad data even if V_diff is still 2 V.

Twisted-pair CAN cable has a characteristic impedance of roughly 120 ohm (wave impedance, not DC resistance). An unconnected cable reads OL on a multimeter.

Put one 120 ohm resistor at each end of the main bus trunk so waves do not reflect back (reflection coefficient = (ZL - Z0) / (ZL + Z0)). With both ends terminated, the two resistors sit in parallel and give a 60 ohm load.

Power-off multimeter check across CAN_H and CAN_L:
- around 60 ohm: both 120 ohm terminators present
- around 120 ohm: one terminator missing
- around 40 ohm: extra third terminator loading the bus
- OL: no terminators installed
- around 0 ohm: CAN_H and CAN_L shorted

Other physical rules:
- For EMI filtering, split each 120 ohm end into two 60 ohm resistors with a 4.7 nF capacitor from the midpoint to GND.
- Keep stubs (T-branches off the main cable) under 0.3 m at 1 Mbps.
- Going recessive to dominant (0 to 2 V) is fast because the transceiver drives it actively. Returning dominant to recessive (2 to 0 V) turns both MOSFETs off, so bus capacitance drains only through the 60 ohm terminators (tau = 60 * C_total). Too much capacitance from cables or TVS diodes slows down the falling edge.

## Transceiver: SN65HVD230 (SLOS346O)

Selected because it runs at 3.3 V directly with the STM32F407.

- Supply VCC: 3.0 to 3.6 V
- Common-mode range V_IC: -2 V to +7 V
- Single-pin operating voltage V_I: -2.5 V to +7.5 V
- Dominant output V_OD(D) across 60 ohm: 1.5 V min, 2.0 V typ, 3.0 V max
- Receiver threshold: above 900 mV is dominant (0), below 500 mV is recessive (1), 100 mV hysteresis
- Driver propagation delay at Rs = 0 V: tPLH 85 ns max, tPHL 120 ns max
- Total loop delay at Rs = 0 V: t(LOOP1) 115 ns max, t(LOOP2) 135 ns max (use max, not typ)
- RS pin (pin 8): GND = high-speed mode, 10k or 100k to GND = slope control (100k pushes tPHL max to 1200 ns, too slow for 1 Mbps), VCC = standby listen-only
- On our breakout board: RS is tied to GND by default, and CAN_H to CAN_L measures OL (no onboard 120 ohm resistor, so external termination is required).

Collision safety (wired-AND):
- Sending 1 (recessive) turns both internal MOSFETs off.
- Sending 0 (dominant) turns both MOSFETs on and drives about 2 V across the 60 ohm bus.
- Series diodes block reverse current. If one node sends 0 and another sends 1 at the same time, there is no short circuit and 0 wins on the wire.

## Frame format

CAN is message-based. Frames carry an ID (meaning and priority), not a receiver address.

Standard 11-bit: [SOF][ID:11][RTR][IDE=0][r0][DLC:4][Data:0-8B][CRC:15][CD][ACK][AD][EOF:7][IFS:3]
Extended 29-bit: [SOF][Base:11][SRR=1][IDE=1][Ext:18][RTR][r1][r0][DLC:4][Data:0-8B][CRC:15][CD][ACK][AD][EOF:7][IFS:3]

- SOF is a single 0 bit that synchronizes all nodes.
- Arbitration: lower ID wins because 0 dominates 1. Each transmitter reads RXD while sending; if it sends 1 and reads 0, it stops driving and switches to receiving without losing data.
- Standard vs Extended with the same 11-bit base ID: bit 12 ties (RTR=1 vs SRR=1), then at bit 13 Standard sends IDE=0 while Extended sends IDE=1, so the Standard frame wins (even if it is a Remote frame).
- RTR: 0 for data frame, 1 for remote request (0 data bytes).
- DLC: 0 to 8 bytes (values 9 to 15 clamp to 8 in Classic CAN).
- CRC-15: polynomial 0x4599, computed in hardware over unstuffed SOF through Data.
- ACK: transmitter sends 1; any receiver with a valid CRC pulls that slot to 0. Reading back 1 means no node acknowledged (ACK error).
- EOF is 7 ones, followed by 3 ones for IFS (interframe space).
- Bit stuffing: from SOF through CRC, after 5 identical bits in a row the transmitter inserts 1 opposite bit and receivers remove it. This guarantees clock edges for sync and prevents data from looking like a 6-bit error flag or 7-bit EOF.
- Worst-case 8-byte frame including IFS: 135 bits (standard) or 160 bits (extended).

## Bit timing

Each CAN bit is split into Time Quanta (TQ): 1 fixed SYNC segment, BS1 (covers propagation delay plus Phase_Seg1), and BS2 (Phase_Seg2). The sample point sits between BS1 and BS2, typically between 75% and 87.5%.

  TQ period    = Prescaler / f_CAN_CLK
  Total TQ     = 1 + BS1 + BS2
  Baud rate    = f_CAN_CLK / (Prescaler * Total TQ)
  Sample point = (1 + BS1) / Total TQ * 100%

Limits on STM32 bxCAN: BS1 is 1 to 16, BS2 is 1 to 8, SJW is 1 to 4 (SJW <= BS2). Note that the CAN_BTR register stores value - 1 for BRP, TS1, TS2, and SJW.

Example presets assuming APB1 = 42 MHz (168 MHz SYSCLK):
- 1 Mbps:   Prescaler 2,  BS1 16, BS2 4, SJW 1 -> 21 TQ, 81.0% sample point
- 500 kbps: Prescaler 4,  BS1 16, BS2 4, SJW 1 -> 21 TQ, 81.0% sample point
- 250 kbps: Prescaler 8,  BS1 16, BS2 4, SJW 1 -> 21 TQ, 81.0% sample point
- 125 kbps: Prescaler 16, BS1 16, BS2 4, SJW 1 -> 21 TQ, 81.0% sample point

Confirm your actual APB1 clock and ESP32 TWAI timing settings match in baud rate and sample point. On classic ESP32 (80 MHz APB), ESP-IDF's default 500 kbps and 1 Mbps macros use 20 TQ (tseg_1 = 15, tseg_2 = 4, sjw = 3) for an 80.0% sample point. (ESP32 variants on a 40 MHz clock source use different defaults.)

Propagation delay must fit inside BS1: t_Prop >= 2 * (t_cable + t_loop), where t_cable is roughly 5 ns/m and t_loop is your transceiver's max loop delay (135 ns on SN65HVD230 at Rs = 0 V).

Always use an external crystal (HSE) rather than STM32's internal RC oscillator (HSI, roughly ±1% drift). At 1 Mbps, small clock mismatches cause sync loss during long flat runs of bits.

## Error handling and fault confinement

Each controller keeps two hardware counters: TEC (transmit) and REC (receive).
- Transmit error: TEC + 8 | Transmit ok: TEC - 1
- Receive error:  REC + 1 | Receive ok:  REC - 1

Three states:
- Error Active (TEC < 128 and REC < 128): sends 6 dominant 0s as an error flag.
- Error Passive (TEC >= 128 or REC >= 128): sends 6 recessive 1s and waits 8 extra idle bits before transmitting again.
- Bus-Off (TEC > 255): disconnects TXD from the bus. Recovery requires seeing 128 occurrences of 11 consecutive recessive bits (auto if ABOM = 1 in CAN_MCR).

No-ACK exception (CAN 2.0B): if no other node sends ACK (disconnected, wrong baud, or listen-only), a transmitter climbs to TEC = 128 (Error Passive) and stays there. ACK errors while already Error Passive do not push TEC into Bus-Off.

## STM32F407 bxCAN basics (DS8626 / RM0090 Ch. 32)

- CAN1 and CAN2 sit on APB1 (42 MHz max).
- Alternate function is AF9.
  - CAN1: PD0/PD1 (free on Discovery), PB8/PB9 (often I2C1), PA11/PA12 (shared with USB OTG FS).
  - CAN2: PB12/PB13, PB5/PB6.
- CAN1 and CAN2 share 28 hardware filter banks, split by CAN1->FMR (CAN2SB). CAN2 cannot access filter SRAM without CAN1's clock enabled in RCC->APB1ENR.
- Mode sequence: resets in SLEEP (SLAK = 1). Clear SLEEP and set INRQ, then wait for MSR.INAK = 1 to enter INIT (only place to modify BTR). Clear INRQ to enter NORMAL; hardware waits for 11 consecutive recessive bits on CANRX.
- 3 TX mailboxes (sTxMailBox[3]): ID priority by default, or FIFO order when TXFP = 1.
- 28 filter banks (sFilterRegister[28]): 32-bit or 16-bit, mask or list mode, routed to FIFO0 or FIFO1.
- 2 RX FIFOs (sFIFOMailBox[2]), 3 frames deep each. Overrun sets FOVR if polling or ISR does not drain and release slots (RFOM) fast enough.
- Interrupt vectors per instance: TX, RX0, RX1, SCE.
- Base addresses: CAN1 = 0x40006400, CAN2 = 0x40006800.
  - Core registers (MCR, MSR, TSR, RF0R, RF1R, IER, ESR, BTR): 0x000 to 0x01C
  - TX mailboxes: 0x180 to 0x1AC
  - RX FIFOs: 0x1B0 to 0x1CC
  - Filter control (FMR, FM1R, FS1R, FFA1R, FA1R): 0x200 to 0x21C
  - Filter banks: 0x240 to 0x31C

Important register trap: flags in TSR, RF0R, and RF1R are rc_w1 (cleared by writing 1; writing 0 leaves them alone). Do not use |= because it reads and writes back other active flags and wipes them:

```c
CAN1->TSR |= CAN_TSR_RQCP0;  // wrong: clears other active flags too
CAN1->TSR  = CAN_TSR_RQCP0;  // right: clears only RQCP0
```

## References

- ISO 11898-2
- Bosch CAN Specification 2.0B
- TI SLOS346O (SN65HVD230/231/232)
- ST DS8626 (STM32F407VGT6)
- ST RM0090 Ch. 32 (bxCAN)
- CMSIS stm32f407xx.h
