#include "client.hpp"
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <windows.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib") // Link against Winsock library
#pragma once
class Server {
public:
  WSADATA wsaData;
  sockaddr_in serverAddr{};
  SOCKET serverSocket;
  u_long mode = 1;
  //  std::map<int, std::shared_ptr<Client>> clients;
  std::vector<Client> clients;

  void Init() {
    std::cout << "init started\n";
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
      std::cerr << "WSAStartup failed\n";
      abort();
    }

    this->serverSocket = this->createTcpSocket();

    ioctlsocket(serverSocket, FIONBIO, &mode); // non-blocking

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY; // Listen on all interfaces
    serverAddr.sin_port = htons(3333);       // Port 8080
                                             //
    BindSocket();
    ListenSocket();
    //  acceptClient();
  }

  SOCKET createTcpSocket() {
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
      std::cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
      WSACleanup();
      abort();
    }

    return serverSocket;
    std::cout << "created tcp serverSocket\n";
  }

  void BindSocket() {
    if (bind(serverSocket, (SOCKADDR *)&serverAddr, sizeof(serverAddr)) ==
        SOCKET_ERROR) {
      std::cerr << "Bind failed: " << WSAGetLastError() << "\n";
      closesocket(serverSocket);
      WSACleanup();
      abort();
    }
  }
  void ListenSocket() {
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
      std::cerr << "Listen failed: " << WSAGetLastError() << "\n";
      closesocket(serverSocket);
      WSACleanup();
      abort();
    }
    std::cout << "Server listening on port ...\n";
  }

  void acceptClient(fd_set& readfds) {
    Client c(0);
//    auto clientPtr = std::make_shared<Client>(0);
    if (FD_ISSET(serverSocket, &readfds)) {
      c.clientSocket = accept(serverSocket, nullptr, nullptr);
      if (c.clientSocket != INVALID_SOCKET) {
        ioctlsocket(c.clientSocket, FIONBIO, &mode); // make client non-blocking
        clients.push_back(c);
        std::cout << "Client connected\n";
        // TODO: perform WebSocket handshake here
      }
    }

    /*

        clientPtr->clientSocket =
            accept(serverSocket, (SOCKADDR *)&clientPtr->clientAddr,
                   &clientPtr->clientSize);
        if (clientPtr->clientSocket == INVALID_SOCKET) {
          std::cerr << "Accept failed: " << WSAGetLastError() << "\n";
          closesocket(serverSocket);
          WSACleanup();
          abort();
        }
        clients[id] = clientPtr;*/
    std::cout << "Client connected.\n";
  }

private:
};
