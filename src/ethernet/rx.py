#hello test
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(("0.0.0.0", 50001))
while True:
    data, addr = s.recvfrom(2048)
    print(addr, data)
