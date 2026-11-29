import socket
import time

client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

client.connect(("127.0.0.1", 80))

client.sendall(b"GET / HTTP/1.1\r\nHost: localhost\r\n\r\n")

time.sleep(2)

client.shutdown(socket.SHUT_WR)

time.sleep(2)

client.close()