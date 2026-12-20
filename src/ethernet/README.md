## STM32F407 Setup
1. Sytemcore -> RCC: HSE = Crystal/Ceramic Resonator
2. Systemcore -> Debug: Serial Wire
3. Clock Config: Input Frequency:  8 Mhz, PLL Source Mux: HSE, System Clock Mux: PLLCLK, HCLK: 168 Mhz
4. ETH: RMII, NVIC: Enable Global Interrupt
5. Middleware -> LWIP: Enable
    - General Settings:
        -LWIP_DHCP: Disabled
        -IP_ADDRESS 192.168.10.2, NETMASK_ADDRESS 255.255.255.0, GATEWAY_ADDRESS 0.0.0.0
    - Key Options: MEM_SIZE: set at least 10240.
    - Platform Settings: PHY driver: LAN8742

## Pi Setup 
```bash
sudo ip addr add 192.168.10.1/24 dev eth0
sudo ip link set eth0 up

#check if connection detected
ping -c 3 192.168.10.2

#terminal 1
sudo tcpdump -i eth0 -n -X udp dst port 50001

#terminal 2
python3 rx.py
```