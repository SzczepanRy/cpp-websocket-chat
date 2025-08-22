#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <winsock2.h>

#include "Parse.hpp"
#include <windows.h>

#pragma once
#pragma comment(lib, "ws2_32.lib") // Link against Winsock library

class Client {
public:
  int ID;
  sockaddr_in clientAddr{};
  int clientSize = sizeof(clientAddr);
  SOCKET clientSocket;
  std::string clientKey;
  std::vector<char> recvBuffer;
  bool handshakeDone = false;
  Client(int id) {
    ID = id; // here i should gen the sokcet key
  };

  std::string decodeFrame() {
    size_t bufSize = recvBuffer.size();
    if (bufSize < 2)
      return ""; // not enough for header

    uint8_t fin = recvBuffer[0] & 0x80;
    uint8_t opcode = recvBuffer[0] & 0x0F;
    bool masked = recvBuffer[1] & 0x80;
    uint64_t payloadLen = recvBuffer[1] & 0x7F;

    size_t pos = 2;

    // Extended payload length
    if (payloadLen == 126) {
      if (bufSize < pos + 2)
        return ""; // wait for more data
      payloadLen =
          ((uint8_t)recvBuffer[pos] << 8) | (uint8_t)recvBuffer[pos + 1];
      pos += 2;
    } else if (payloadLen == 127) {
      if (bufSize < pos + 8)
        return "";
      payloadLen = 0;
      for (int i = 0; i < 8; ++i)
        payloadLen = (payloadLen << 8) | (uint8_t)recvBuffer[pos + i];
      pos += 8;
    }

    // Mask
    uint8_t mask[4] = {0};
    if (masked) {
      if (bufSize < pos + 4)
        return "";
      for (int i = 0; i < 4; ++i)
        mask[i] = recvBuffer[pos + i];
      pos += 4;
    }

    // Payload
    if (bufSize < pos + payloadLen)
      return ""; // wait for more data
    std::vector<char> payload(payloadLen);
    for (uint64_t i = 0; i < payloadLen; ++i) {
      payload[i] = recvBuffer[pos + i];
      if (masked)
        payload[i] ^= mask[i % 4];
    }

    // Remove processed bytes
    recvBuffer.erase(recvBuffer.begin(), recvBuffer.begin() + pos + payloadLen);

    if (opcode == 0x8) { // close frame
      closesocket(clientSocket);
      return "";
    }

    return std::string(payload.begin(), payload.end());
  }

  std::vector<uint8_t> makeWebSocketFrame(const std::string &msg) {
    std::vector<uint8_t> frame;

    frame.push_back(0x81);

    size_t len = msg.size();

    if (len <= 125) {
      frame.push_back(static_cast<uint8_t>(len));
    } else if (len <= 65535) {
      frame.push_back(126);
      frame.push_back((len >> 8) & 0xFF);
      frame.push_back(len & 0xFF);
    } else {
      frame.push_back(126);
      for (int i = 7; i >= 0; i--) {
        frame.push_back((len >> (8 * i)) & 0xFF);
      }
    }

    frame.insert(frame.end(), msg.begin(), msg.end());

    return frame;
  }

  void sendTestResponse() {
    auto res = makeWebSocketFrame("server res!");

    int result =
        send(this->clientSocket, reinterpret_cast<const char *>(res.data()),
             res.size(), 0);
    std::cout << "write\n";
    if (result == SOCKET_ERROR) {
      std::cerr << "Send failed: " << WSAGetLastError() << "\n";
      closesocket(clientSocket);
    } else {
      std::cout << "Sent " << result << " bytes.\n";
    }
  }

  void sendResponse(std::string val) {
    auto res = makeWebSocketFrame(val);

    std::cout<< "send to client " << clientSocket << "\n";
    int result =
        send(this->clientSocket, reinterpret_cast<const char *>(res.data()),
             res.size(), 0);
    std::cout << "write\n";
    if (result == SOCKET_ERROR) {
      std::cerr << "Send failed: " << WSAGetLastError() << "\n";
      closesocket(clientSocket);
    } else {
      std::cout << "Sent " << result << " bytes.\n";
    }
  }


  void sendUpgrade(std::string WsKey) {

    clientKey = WsKey;

    std::string acceptKey = Parse::generateAcceptKey(WsKey);

    std::string response = "HTTP/1.1 101 Switching Protocols\r\n"
                           "Upgrade: websocket\r\n"
                           "Connection: Upgrade\r\n"
                           "Sec-WebSocket-Accept: " +
                           acceptKey + "\r\n\r\n";
    int result =
        send(this->clientSocket, response.c_str(), response.length(), 0);
    if (result == SOCKET_ERROR) {
      std::cerr << "Send failed: " << WSAGetLastError() << "\n";
      closesocket(clientSocket);
    } else {
      std::cout << "Sent " << result << " bytes.\n";
    }
  }

  void print() {
    std::cout << " clientSocket " << this->clientSocket << " id " << this->ID
              << "\n";
  }
};
