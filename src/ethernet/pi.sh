sudo ip addr add 192.168.10.1/24 dev eth0
ip -br addr show eth0

ethtool eth0

nc -u -l 50001

import socket

s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(("0.0.0.0", 50001))
print("listening on UDP 50001...")
while True:
    data, addr = s.recvfrom(2048)
    print(addr, data)
    
    
sudo tcpdump -i eth0 -n -e -A 'udp port 50001'