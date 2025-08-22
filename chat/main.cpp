#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>

#include "Parse.hpp"
#include "file.hpp"
#include "server.hpp"
#include <windows.h>

// def for clients
// SOCKET Client::clientSocket;
// int Client::ID;
//
#pragma comment(lib, "ws2_32.lib") // Link against Winsock library

int main() {

  File F;
  // int ids = 0;
  Server server;
  server.Init();

  while (true) {

    fd_set readfds;
    FD_ZERO(&readfds);

    FD_SET(server.serverSocket, &readfds);
    SOCKET maxSock = server.serverSocket;

    for (auto &c : server.clients) {
      FD_SET(c.clientSocket, &readfds);
      if (c.clientSocket > maxSock)
        maxSock = c.clientSocket;
    }

    //////////
    std::string requestBuffer;
    char buffer[1024] = {};

    timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 10000; // 10ms
    int activity = select(maxSock + 1, &readfds, nullptr, nullptr, &tv);
    if (activity <= 0)
      continue;

    if (FD_ISSET(server.serverSocket, &readfds)) {
      server.acceptClient(readfds);
    }

    for (auto it = server.clients.begin(); it != server.clients.end();) {

      std::cout << "client socket " << it->clientSocket << "\n";

      if (FD_ISSET(it->clientSocket, &readfds)) {
        char buf[2048] = {};
        int bytes = recv(it->clientSocket, buf, sizeof(buf), 0);

        std::cout << "bytes " << bytes << "\n";
        if (bytes > 0) {
          std::string msg(buf, buf + bytes);

          std::cout << "Client says msq: " << msg << "\n";

          if (!it->handshakeDone) {
            // Still waiting for HTTP upgrade request
            std::string msg(buf, buf + bytes);
            if (msg.find("Upgrade: websocket") != std::string::npos) {
              std::string key = Parse::getWSKey(msg);
              it->sendUpgrade(key);
              it->handshakeDone = true;
              std::cout << "Handshake complete for client " << it->clientSocket
                        << "\n";
            }
          } else {

            it->recvBuffer.insert(it->recvBuffer.end(), buf, buf + bytes);
            std::string message;
            while (!(message = it->decodeFrame()).empty()) {
              std::cout << "Client says: " << message << "\n";

              if(message != "/update" && message != "/quit"){
                F.log(message);
              }


              std::string logs = F.readFile();
              std::cout << "logs =========================================\n"
                        << logs << "\n==================================\n";

              // boradcast to all clients ?
              for (auto &c : server.clients) {
                c.sendResponse(logs);
              }
            }
          }
          msg.clear();

          // TODO: process WebSocket frame

        } else if (bytes == 0 || WSAGetLastError() != WSAEWOULDBLOCK) {
          std::cout << "Client disconnected\n";
          closesocket(it->clientSocket);
          it = server.clients.erase(it);
          continue;
        }
      }
      ++it;
    }
  }
  std::cout << "client detached \n";
  ///
  // closesocket(server.clientSocket);
  closesocket(server.serverSocket);
  WSACleanup();
  return 0;
}
// g++ -o main main.cpp -lws2_32
