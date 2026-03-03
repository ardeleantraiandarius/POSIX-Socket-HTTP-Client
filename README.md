# POSIX Socket HTTP Client

## Project Overview
This repository contains a command-line HTTP client written in C. It interacts directly with web servers using low-level POSIX sockets, bypassing high-level libraries. The application features an interactive menu that guides the user through the fundamental phases of network communication: DNS resolution, TCP connection, HTTP data transfer, and closing the connection.

## How It Works (Code Breakdown)
The logic of the application is built on the standard TCP/IP communication model. Here is an explanation of the core mechanics implemented in the code:

### 1. Initialization and DNS Resolution
* **Socket Descriptor:** The connection starts with an invalid state (`sockfd = -1`).
* **DNS Lookup:** Before connecting, the application uses `gethostbyname()` to ask the DNS server to translate the human-readable domain (e.g., `www.yahoo.com`) into a real IP address.
* **Network Byte Order:** The port number (80) is converted using `htons()` to ensure compatibility across different computer architectures (endianness) before establishing the connection.

### 2. TCP Connection
* **Socket Creation:** The program requests a TCP communication descriptor from the Linux OS using `socket(AF_INET, SOCK_STREAM, 0)`.
* **3-Way Handshake:** The `connect()` function is called to initiate the physical link with the server, verifying if the server is active and accepting connections on port 80.

### 3. HTTP GET Request
* Once connected, the client constructs a raw HTTP request: `GET / HTTP/1.0\r\n\r\n`. 
* This specifically asks the server for the root page (`/`) and declares the use of the HTTP/1.0 protocol. The request is pushed through the socket using the `send()` function.

### 4. Data Reception and Memory Safety
Web pages are rarely sent in a single piece; they arrive in multiple network packets. 
* **The `recv()` Loop:** The application uses a `while` loop to catch these data chunks. The return value (`n`) is strictly monitored:
  * `n > 0`: Bytes successfully received.
  * `n == 0`: The server finished sending data and closed the connection.
  * `n < 0`: A read error occurred.
* **Buffer Overrun Prevention:** `recv()` only returns a raw stream of bytes. The code manually appends a NULL terminator (`\0`) at the end of every received chunk to ensure `printf` functions correctly without reading adjacent garbage memory.
* **File I/O:** The safe chunks are immediately appended to a local `index.html` file.

### 5. Closing the Connection
* **Stateless Protocol:** Because HTTP/1.0 is a stateless protocol, the server automatically cuts the connection after transmitting the requested file.
* **Resource Management:** The client explicitly calls `close(sockfd)` to free operating system resources and avoid leaving dangling connections on the network.

## Compilation and Usage
1. Compile the code using GCC:
   `gcc http_client.c -o http_client`
2. Run the executable (Native Linux or WSL):
   `./http_client`
3. Use the interactive menu to connect, send the GET request, and download the webpage.
