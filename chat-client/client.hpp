#include <atomic>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib") // Link against Winsock library
#pragma once

class Client {
public:
  WSADATA wsaData;
  SOCKET clientSocket = INVALID_SOCKET;
  sockaddr_in serverAddr{};
  std::atomic<bool> running;
  std::queue<std::string> messageQueue;
  std::thread recvThread;
  std::mutex queueMutex;

  void init() {
    std::cout << "init started\n";
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
      std::cerr << "WSAStartup failed\n";
      abort();
    }

    clientSocket = createTcpSocket();

    u_long mode = 0;
    ioctlsocket(clientSocket, FIONBIO, &mode);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port =
        htons(3333); // Replace with your WebSocket server port

    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);
    connectTcpClient();

    sendHandshake();
    mode = 1;
    ioctlsocket(clientSocket, FIONBIO, &mode);
  }

  void close() {
    running = false;
    if (clientSocket != INVALID_SOCKET) {
      shutdown(clientSocket, SD_BOTH);
      closesocket(clientSocket);
    }
    if (recvThread.joinable())
      recvThread.join();
  }

  SOCKET createTcpSocket() {

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
      std::cerr << "Socket creation failed.\n";
      WSACleanup();
    }
    return sock;
  }

  void connectTcpClient() {
    if (connect(clientSocket, (sockaddr *)&serverAddr, sizeof(serverAddr)) ==
        SOCKET_ERROR) {
      std::cerr << "Connection failed.\n";
      closesocket(clientSocket);
      WSACleanup();
    }
  }

  void sendHandshake() {
    const char *handshake =
        "GET /chat HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n" // demo key
        "Sec-WebSocket-Version: 13\r\n\r\n";

    send(clientSocket, handshake, (int)strlen(handshake), 0);

    char buffer[2048];
    int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytes <= 0) {
      std::cerr << "Handshake failed.\n";
      closesocket(clientSocket);
      WSACleanup();
    }
    buffer[bytes] = '\0';
    std::cout << "Handshake response:\n" << buffer << "\n";
  }

  void sendSocketMessage(std::string message) {

    char buffer[2048];
    auto frame = encodeFrame(message);
    send(clientSocket, (const char *)frame.data(), (int)frame.size(), 0);

    // 7. Receive a WebSocket frame
    int bytes = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (bytes > 0) {
      std::vector<uint8_t> incoming(buffer, buffer + bytes);
      std::string decoded = decodeFrame(incoming);
      std::cout << "Received: " << decoded << "\n";
    }
  }

  void receiver() {
    char buffer[2048];
    while (running) {
      int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
      if (bytes > 0) {
        buffer[bytes] = '\0';
        {
          std::lock_guard<std::mutex> lock(queueMutex);
          messageQueue.push(std::string(buffer));
        }
      } else if (bytes == 0) {
        std::cout << "\nServer disconnected.\n";
        running = false;
        break;
      } else {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) {
          std::this_thread::sleep_for(std::chrono::milliseconds(50));
          continue;
        }
        std::cerr << "\nrecv() failed: " << err << "\n";
        running = false;
        break;
      }
    }
  }
  void startReadLoop() {
    running = true; // make sure it starts enabled
    recvThread = std::thread(&Client::receiver, this);
  }

  ///////////////////////////////////
  ///

  std::vector<uint8_t> encodeFrame(const std::string &msg) {
    std::vector<uint8_t> frame;
    frame.push_back(0x81); // FIN + text frame (opcode 0x1)

    size_t len = msg.size();
    if (len <= 125) {
      frame.push_back(0x80 | (uint8_t)len); // MASK bit set
    } else if (len <= 65535) {
      frame.push_back(0x80 | 126);
      frame.push_back((len >> 8) & 0xFF);
      frame.push_back(len & 0xFF);
    } else {
      frame.push_back(0x80 | 127);
      for (int i = 7; i >= 0; i--)
        frame.push_back((len >> (8 * i)) & 0xFF);
    }

    // Generate random 4-byte mask key
    uint8_t mask[4];
    for (int i = 0; i < 4; i++)
      mask[i] = rand() % 256;
    frame.insert(frame.end(), mask, mask + 4);

    // Apply mask
    for (size_t i = 0; i < len; i++)
      frame.push_back(msg[i] ^ mask[i % 4]);

    return frame;
  }

  // Helper: decode WebSocket frame (server -> client is unmasked)
  static std::string decodeFrame(const std::vector<uint8_t> &frame) {
    if (frame.size() < 2)
      return "";

    size_t len = frame[1] & 0x7F;
    size_t offset = 2;

    if (len == 126) {
      len = (frame[2] << 8) | frame[3];
      offset = 4;
    } else if (len == 127) {
      len = 0;
      for (int i = 0; i < 8; i++)
        len = (len << 8) | frame[2 + i];
      offset = 10;
    }

    return std::string(frame.begin() + offset, frame.begin() + offset + len);
  }

  ~Client() {
    close();
    WSACleanup();
  }
};
