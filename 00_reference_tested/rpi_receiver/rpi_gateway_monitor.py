"""
REFERENCE CODE ONLY — Raspberry Pi 4 Live UDP Decoder & Monitor
Listens on UDP Port 5005 for 496-byte batches from STM32F407 Gateway.
Run: python3 rpi_gateway_monitor.py
"""
import socket, struct, zlib, time

UDP_IP        = "0.0.0.0"
UDP_PORT      = 5005
EXPECTED_SIZE = 496  # 12B Header + (20 * 24B Records) + 4B CRC32

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))
print(f"=== SDV Universal Ethernet Gateway Monitor Listening on UDP :{UDP_PORT} ===")

last_seq   = None
pkt_drops  = 0
crc_errors = 0
counts = {"UART": 0, "I2C": 0, "SPI": 0, "CAN_MOTOR": 0, "CAN_BMS": 0, "CAN_VIP": 0}
latest = {"UART": "-", "I2C": "-", "SPI": "-", "CAN_MOTOR": "-", "CAN_BMS": "-", "CAN_VIP": "OK"}
last_print = time.time()

while True:
    data, addr = sock.recvfrom(1024)
    if len(data) != EXPECTED_SIZE:
        continue

    # 1. Verify IEEE 802.3 CRC32 checksum
    calc_crc = zlib.crc32(data[:-4]) & 0xFFFFFFFF
    recv_crc, = struct.unpack('<I', data[-4:])
    if calc_crc != recv_crc:
        crc_errors += 1
        continue

    # 2. Unpack 12-Byte UDP Batch Header (Little-Endian)
    magic, rec_count, seq_num, tx_time_us = struct.unpack('<HHII', data[:12])
    if magic != 0xAA55:
        continue

    # 3. Track UDP sequence gaps (handles STM32 reboot cleanly)
    if last_seq is not None:
        if seq_num > last_seq + 1:
            pkt_drops += (seq_num - last_seq - 1)
        elif seq_num < last_seq:
            pkt_drops = 0  # Gateway restarted
    last_seq = seq_num

    # 4. Unpack each 24-Byte Universal Record inside the batch
    max_internal_latency_us = 0
    for i in range(min(rec_count, 20)):
        off = 12 + (i * 24)
        ts_us, sig_id, bus, length, raw = struct.unpack('<IHBB16s', data[off:off+24])
        payload = raw[:length]

        latency = (tx_time_us - ts_us) & 0xFFFFFFFF
        if latency > max_internal_latency_us:
            max_internal_latency_us = latency

        if bus == 4:  # CAN
            if sig_id == 0x101 and length >= 4:
                rpm, trq = struct.unpack('<HH', payload[:4])
                counts["CAN_MOTOR"] += 1
                latest["CAN_MOTOR"] = f"RPM={rpm} | Trq={trq} Nm (ts={ts_us}us)"
            elif sig_id == 0x205 and length >= 4:
                volt, temp = struct.unpack('<HH', payload[:4])
                counts["CAN_BMS"] += 1
                latest["CAN_BMS"] = f"Volt={volt/100.0:.2f}V | Temp={temp}C"
            elif sig_id == 0x050:
                counts["CAN_VIP"] += 1
                latest["CAN_VIP"] = f"URGENT BRAKE! Internal Latency={latency} us"

        elif bus == 3:  # SPI
            counts["SPI"] += 1
            latest["SPI"] = f"Raw Hex: {payload.hex(' ')}"

        elif bus == 2:  # I2C
            counts["I2C"] += 1
            latest["I2C"] = f"Addr 0x{sig_id:02X} | Raw Hex: {payload.hex(' ')}"

        elif bus == 1:  # UART
            counts["UART"] += 1
            latest["UART"] = payload.decode('utf-8', errors='replace').strip()

    # 5. Refresh live terminal view every 0.5 s
    if time.time() - last_print >= 0.5:
        last_print = time.time()
        print("\033[H\033[J", end="")
        print("================ SDV ZONAL ETHERNET GATEWAY (LIVE) ================")
        print(f"UDP Seq#: {seq_num:<8} | Drops: {pkt_drops:<4} | CRC Errs: {crc_errors:<4} | Max Batch Delay: {max_internal_latency_us} us")
        print("-" * 67)
        print(f"[CAN 0x101 FAST] ({counts['CAN_MOTOR']:6d}) -> {latest['CAN_MOTOR']}")
        print(f"[CAN 0x205 SLOW] ({counts['CAN_BMS']:6d}) -> {latest['CAN_BMS']}")
        print(f"[CAN 0x050 VIP ] ({counts['CAN_VIP']:6d}) -> {latest['CAN_VIP']}")
        print(f"[SPI3 DMA 200Hz] ({counts['SPI']:6d}) -> {latest['SPI']}")
        print(f"[I2C1     20Hz ] ({counts['I2C']:6d}) -> {latest['I2C']}")
        print(f"[UART3 DMA IDLE] ({counts['UART']:6d}) -> {latest['UART']}")
        print("=" * 67)