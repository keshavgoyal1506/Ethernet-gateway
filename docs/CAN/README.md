<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/1706729f-5a22-4b54-b951-55c1dcdf1855" />
# CAN 2.0A / 2.0B Notes

Notes from going through Bosch CAN 2.0B, ISO 11898-2, TI SN65HVD230 (`SLOS346O`), and ST `DS8626` / `RM0090` (Ch. 32) for STM32F407 bxCAN talking to ESP32 (TWAI) nodes over a real multi-node bus.

## Bus setup
```text
[STM32F407 CAN1]--[SN65HVD230]===120 ohm===[ESP32 TWAI + transceiver]===120 ohm===[other nodes]
```
- Physical bus, not loopback. ESP32 nodes send a range of CAN IDs with changing payload values.
- All nodes must share: common GND, same baud rate, close sample point, and `120 ohm` termination at the two ends of the trunk.
- ESP32 TWAI (ISO 11898-1 / CAN 2.0A/B) runs on `80 MHz` APB clock and needs an external `3.3 V` transceiver.

## Physical layer
- Single-ended lines pick up ground noise. CAN uses a twisted pair (`CAN_H`, `CAN_L`) and reads only the difference:
  - `V_diff = CAN_H - CAN_L`
  - `V_cm = (CAN_H + CAN_L) / 2`
- Noise hits both wires equally, so subtraction cancels it.
- Pins still have to stay inside the transceiver's local common-mode range (`-2 V` to `+7 V` on SN65HVD230). Example: A sends `3.5 V / 1.5 V`, B's GND shifts `-6 V` lower -> B sees `9.5 V / 7.5 V`. `V_diff` is still `2 V`, but `V_cm` is `+8.5 V` and clips the receiver.

## Termination and reflections
- Signal speed on twisted pair is roughly `5 ns/m`. Characteristic impedance `Z0 = sqrt(L'/C') ≈ 120 ohm`.
- That `120 ohm` is wave impedance, not DC resistance. An open cable reads `OL` on a multimeter.
- Reflection: `Γ = (ZL - Z0) / (ZL + Z0)`
  - open -> `+1` (ringing/overshoot)
  - short -> `-1` (undershoot)
  - `120 ohm` -> `0` (no reflection)
- Put `120 ohm` at both ends of the trunk (`120 || 120 = 60 ohm` bus load). One resistor only protects one end.
- Power-off multimeter check across `CAN_H`/`CAN_L`: `~60 ohm` ok, `~120 ohm` one missing, `~40 ohm` extra 3rd resistor, `OL` none, `~0 ohm` shorted.
- Split termination for EMI: two `60 ohm` resistors with `4.7 nF` from midpoint to GND. Differential swings cancel at midpoint; common-mode noise dumps to GND through `30 ohm || 4.7 nF` (`fc ≈ 1.13 MHz`).
- Stubs: keep `<= 0.3 m` at `1 Mbps` (ISO 11898-2).
- Falling edge is slower than rising edge: dominant is actively driven by MOSFETs, recessive turns both MOSFETs off so bus capacitance discharges only through `60 ohm` (`tau = 60 * C_total`). Example: 20 nodes x `150 pF` TVS = `3 nF` -> `tau = 180 ns` (~`250 ns` just to drop from `2 V` to `0.5 V`, before wire cap at ~`50 pF/m`).

## Transceiver: SN65HVD230 (`SLOS346O`)
Runs at `3.3 V`, connects straight to STM32F407.

- `VCC`: `3.0 - 3.6 V` (sec `8.3`)
- `V_IC` (common-mode): `-2 V` to `+7 V` (sec `8.3`)
- `V_I` (single pin): `-2.5 V` to `+7.5 V` (sec `8.3`)
- `V_OD(D)` across `60 ohm`: `1.5 V` min / `2.0 V` typ / `3.0 V` max (sec `8.5`)
- `V_IT+` (dom): `900 mV` max (`750 mV` typ) | `V_IT-` (rec): `500 mV` min (`650 mV` typ) | `V_hys`: `100 mV` (sec `8.6`)
  - Note: `V_ID = -6 to +6 V` in `8.3` is just the safe input range, not the threshold.
- Driver `tPLH` max `85 ns`, `tPHL` max `120 ns` at `Rs = 0 V` (sec `8.7`)
- Loop delay `t(LOOP1)` at `Rs = 0 V`: `70 ns` typ / `115 ns` max (sec `8.9`). Always size on MAX, not TYP.
- `RS` pin (pin 8): GND = high speed, `10k`/`100k` = slope control (`100k` pushes `tPHL` max to `1200 ns`, unusable at `1 Mbps`), high (`>= 0.75 * VCC`) = standby listen-only.
- Board check: `RS` is tied to GND by default. `CAN_H` to `CAN_L` reads `OL`, so no onboard `120 ohm` resistor; need external `120 ohm` resistors at both ends of the STM32-ESP32 bus.

Wired-AND (why collisions don't short):
- `TXD = 1` (recessive): both MOSFETs off, bus idles near `~2.3 V / 2.3 V` (`0 V` diff).
- `TXD = 0` (dominant): both MOSFETs on, drives `CAN_H -> 60 ohm -> CAN_L -> GND` (~`2 V` diff).
- Series diodes block reverse current. If one node sends `0` and another sends `1`, the `1` node is disconnected so `0` wins cleanly.

## Frame format (CAN 2.0A / 2.0B)
Message-based (no destination address, ID = meaning + priority).

```text
11-bit: [SOF][ID:11][RTR][IDE=0][r0][DLC:4][Data:0-8B][CRC:15][CD][ACK][AD][EOF:7][IFS:3]
29-bit: [SOF][Base:11][SRR=1][IDE=1][Ext:18][RTR][r1][r0][DLC:4][Data:0-8B][CRC:15][CD][ACK][AD][EOF:7][IFS:3]
        |<----------- bit-stuffed (SOF..CRC) ----------->|  |<---- not stuffed ---->|
```

- `SOF`: single `0`, triggers Hard Sync on all nodes.
- Arbitration: lower ID wins (leading `0`s beat `1`s). Node reads `RXD` while transmitting; sends `1` and sees `0` -> stops driving immediately and receives.
- 11-bit vs 29-bit clash: Std Remote (`0x100, RTR=1`) vs Ext Data (`0x100, Ext=1, RTR=0`) ties on the 11-bit base ID and bit 12 (`RTR=1` vs `SRR=1`). At bit 13, Std sends `IDE=0` and Ext sends `IDE=1`, so Std Remote wins.
- `RTR`: `0` data, `1` remote request (0 bytes).
- `DLC`: `0-8` bytes (`9-15` clamped to `8` in Classic CAN).
- `CRC-15`: `0x4599` (`x^15 + x^14 + x^10 + x^8 + x^7 + x^4 + x^3 + 1`), done in hardware shift register on unstuffed `SOF..Data`.
- `ACK`: transmitter sends `1`; every receiver with valid CRC overwrites it with `0` (safe due to Wired-AND). Reading back `1` = ACK error (happens if ESP32 is in listen-only mode or disconnected).
- `EOF`: 7 x `1`. `IFS`: 3 x `1`.
- Bit stuffing: after 5 identical bits in `SOF..CRC`, insert 1 opposite bit (receiver removes it). Keeps sync edges alive and stops data from looking like a 6-bit error flag (`000000`) or 7-bit EOF (`1111111`).
- Worst-case 8-byte frame (`floor((stuffed - 1)/4)`):
  - Std: `98` stuffed, `111` unstuffed (incl. `IFS`), `24` max stuff -> `135` bits (`~7,407` fps @ `1M`, `~3,703` fps @ `500k`)
  - Ext: `118` stuffed, `131` unstuffed, `29` max stuff -> `160` bits (`~6,250` fps @ `1M`, `~3,125` fps @ `500k`)
  - `DLC=0` frames push past `15,000` fps @ `1M`. With multiple ESP32 nodes sending varying values back-to-back, the 3-deep RX FIFO fills fast if polling falls behind.

## Bit timing (`APB1 = 42 MHz`, matched to ESP32 TWAI)
STM32 merges `Prop_Seg + Phase_Seg1` into `BS1` (`1..16`), calls `Phase_Seg2` `BS2` (`1..8`), `SJW` `1..4` (`SJW <= BS2`).

```text
|<-------- Total TQ = 1 + BS1 + BS2 -------->|
| SYNC (1) |       BS1       |^|     BS2     |
                              sample point (75% - 87.5%)
```

- `t_TQ = Prescaler / f_CAN_CLK`
- `Baud = f_CAN_CLK / (Prescaler * Total TQ)`
- `SP % = (1 + BS1) / Total TQ * 100`
- Quick calc: `Prescaler * Total TQ = 42,000,000 / Baud`

Exact `0.00%` error STM32 presets at `42 MHz` (tuned near ESP-IDF's `80.0%` TWAI sample point):

| Baud | Bit time | Prescaler | Total TQ | `t_TQ` | BS1 | BS2 | SJW | SP |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `1 Mbps` | `1000 ns` | `2` | `21` | `47.6 ns` | `16` | `4` | `1` | `81.0%` |
| `500 kbps` | `2000 ns` | `4` | `21` | `95.2 ns` | `16` | `4` | `1` | `81.0%` |
| `250 kbps` | `4000 ns` | `8` | `21` | `190.5 ns` | `16` | `4` | `1` | `81.0%` |
| `125 kbps` | `8000 ns` | `16` | `21` | `381.0 ns` | `16` | `4` | `1` | `81.0%` |

- ESP32 side (`80 MHz` APB): ESP-IDF `TWAI_TIMING_CONFIG_500KBITS()` / `_1MBITS()` use `tseg_1 = 15, tseg_2 = 4, sjw = 3` (`20 TQ`, `SP = 16/20 = 80.0%`), close match to STM32's `81.0%`.
- `CAN_BTR` register takes `value - 1` for `BRP`, `TS1`, `TS2`, `SJW`.
- `Prop_Seg` round-trip check: `t_Prop >= 2 * (t_cable + t_loop)`. For `20 m` (`100 ns`) + SN65HVD230 `115 ns` max -> `430 ns` (`170 ns` conservative -> `540 ns`). `500 kbps` `BS1` above is `16 * 95.2 = 1524 ns`, plenty of margin.
- Sync: Hard Sync on `SOF` only. Resync on `1 -> 0` edges inside frame (stretches `BS1` or shrinks `BS2` up to `SJW`).
- Oscillator tolerance: `df1 <= SJW / (2 * 10 * Total_TQ)`. At `Total_TQ = 21`, `SJW = 1` gives `0.238%` (`SJW = 4` gives `0.952%`). Internal `HSI` RC (`±1%`, up to `2%` node-to-node against ESP32 crystal) breaks `1 Mbps`, especially on `0x00` payloads with fewest edges. Use `HSE` crystal (`±20-50 ppm`).

## Error handling (`TEC` / `REC`)
- TX error: `TEC += 8` | TX ok: `TEC -= 1`
- RX error: `REC += 1` | RX ok: `REC -= 1`
- `Error Active` (`TEC < 128 && REC < 128`): sends 6 x `0` error flag (aborts frame).
- `Error Passive` (`TEC >= 128 || REC >= 128`): sends 6 x `1` error flag, waits 8 extra idle bits before TX.
- `Bus-Off` (`TEC > 255`): TXD forced to `1`, node off the bus. Recovery takes `128` x `11` consecutive recessive bits (`1408` bit times), auto if `ABOM = 1`.
- No-ACK quirk (CAN 2.0B Rule 3, Exception 1): if the other node is powered off, miswired, or in listen-only mode, a transmitting node retries forever, climbs to `TEC = 128` (Error Passive), and stops there. ACK errors in Error Passive don't increment `TEC`, so it never goes Bus-Off.

## STM32F407 bxCAN (`DS8626` / `RM0090` Ch. 32)
- Bus: `CAN1` and `CAN2` on `APB1` (max `42 MHz`).
- Pins (all `AF9`):
  - `CAN1`: `PD0/PD1` (free on Discovery), `PB8/PB9` (often `I2C1`), `PA11/PA12` (USB OTG FS conflict).
  - `CAN2`: `PB12/PB13`, `PB5/PB6`.
- Master/slave trap: `CAN1` and `CAN2` share 28 filter banks (`512 B` SRAM), split by `CAN1->FMR.CAN2SB`. `CAN2` cannot touch filter SRAM on its own, so `CAN1` clock must stay enabled in `RCC->APB1ENR` even if only `CAN2` is used.
- Modes: boots in `SLEEP` (`SLAK=1`). Clear `SLEEP`, set `INRQ`, wait `MSR.INAK=1` (`INIT` mode, only place to write `BTR`). Clear `INRQ` to go `NORMAL` (waits for `11` consecutive recessive bits on `CANRX`, stalls if pin is held low).
- 3 TX mailboxes (`sTxMailBox[3]`): ID priority (default) or FIFO order (`TXFP = 1`, keeps order across burst frames).
- 28 filter banks (`sFilterRegister[28]`): `32`-bit or `16`-bit, Mask or List mode, routed to `FIFO0` or `FIFO1`. Useful for capturing an ID range from multiple ESP32 nodes without filtering in CPU; tags each RX frame with `FMI`.
- 2 x 3-deep RX FIFOs (`sFIFOMailBox[2]`): `FOVR` flags overrun when varying frames arrive faster than software drains them; `RFLM` picks drop-newest vs overwrite, release slot with `RFOM`.
- NVIC vectors per instance: `TX`, `RX0`, `RX1`, `SCE`.
- Addresses (`APB1PERIPH_BASE = 0x4000 0000`): `CAN1 = 0x4000 6400`, `CAN2 = 0x4000 6800`
  - `0x000-0x01C`: `MCR`, `MSR`, `TSR`, `RF0R`, `RF1R`, `IER`, `ESR`, `BTR`
  - `0x180-0x1AC`: `sTxMailBox[3]` (`TIR`, `TDTR`, `TDLR`, `TDHR`)
  - `0x1B0-0x1CC`: `sFIFOMailBox[2]` (`RIR`, `RDTR`, `RDLR`, `RDHR`)
  - `0x200-0x21C`: `FMR`, `FM1R`, `FS1R`, `FFA1R`, `FA1R`
  - `0x240-0x31C`: `sFilterRegister[28]` (`FR1`, `FR2`)
- `rc_w1` bug (`TSR`, `RF0R`, `RF1R`): flags clear by writing `1`, writing `0` leaves them alone. Never use `|=`:
  ```c
  CAN1->TSR |= CAN_TSR_RQCP0;   // bad: reads other active flags and clears them too
  CAN1->TSR  = CAN_TSR_RQCP0;   // safe: clears only RQCP0
  ```

## References
- ISO 11898-2
- Bosch CAN Specification 2.0B
- TI `SLOS346O` (SN65HVD230/231/232)
- ST `DS8626` (STM32F407VGT6)
- ST `RM0090` Ch. 32 (bxCAN)
- CMSIS `stm32f407xx.h`
