#include "client.hpp"

#include <conio.h>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <string>
#include <thread>

#include <string>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib") // Link against Winsock library
                                   //
                                   //
                                   //

int main() {
  Client c;

  std::string username;
  std::cout << "username \n";
  std::getline(std::cin,username);
  username = username +": ";

  c.init();

  c.startReadLoop();

    std::string input;

    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);//not blocking input
    DWORD numEvents = 0;
    INPUT_RECORD buffer;

    while (c.running) {
        {
            std::lock_guard<std::mutex> lock(c.queueMutex);
            while (!c.messageQueue.empty()) {
                std::cout << "\rServer: " << c.messageQueue.front() << "\nYou: " << input;
                c.messageQueue.pop();
            }
        }

        PeekConsoleInput(hStdin, &buffer, 1, &numEvents);
        while (numEvents > 0) {
            ReadConsoleInput(hStdin, &buffer, 1, &numEvents);
            if (buffer.EventType == KEY_EVENT && buffer.Event.KeyEvent.bKeyDown) {
                char ch = buffer.Event.KeyEvent.uChar.AsciiChar;
                if (ch == '\r') { // Enter
                    std::cout << "\n";
                    if (input == "/quit") {
                        c.running = false;
                        break;
                    }
                    c.sendSocketMessage(username+input);
                    input.clear();
                    std::cout << "You: ";
                } else if (ch == '\b' && !input.empty()) { // Backspace
                    input.pop_back();
                    std::cout << "\b \b";
                } else if (ch >= 32) { // Printable characters
                    input += ch;
                    std::cout << ch;
                }
                std::cout.flush();
            }
            PeekConsoleInput(hStdin, &buffer, 1, &numEvents);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

  c.close();
  return 0;
}

// g++ -o main main.cpp -lws2_32 -lcrypt32
