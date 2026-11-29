
import socket

HOST = "127.0.0.1"
PORT = 80

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.settimeout(10)

try:
    print(f"Connecting to {HOST}:{PORT}...")
    sock.connect((HOST, PORT))

    print("TCP connection established!")

    request = (
        "GET / HTTP/1.1\r\n"
        f"Host: {HOST}\r\n"
        "Connection: close\r\n"
        "\r\n"
    )

    sock.sendall(request.encode())
    print("HTTP request sent!")

    print("\n========== SERVER RESPONSE ==========")

    while True:
        try:
            data = sock.recv(4096)

            if not data:
                print("\nServer closed connection.")
                break

            print(data.decode("utf-8", errors="replace"),
                  end="", flush=True)

        except socket.timeout:
            print("\nTimeout waiting for more data.")
            break

except Exception as e:
    print(f"Error: {e}")

finally:
    sock.close()
    print("\nTCP connection closed.")
