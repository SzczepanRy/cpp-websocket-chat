#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <winsock2.h>

#include <wincrypt.h>
#include <windows.h>

#pragma once

class Parse {
public:
   static std::vector<unsigned char> sha1(const std::string &data) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    DWORD hashLen = 20, cbHash = 20;
    BYTE rgbHash[20];

    if (!CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_FULL,
                             CRYPT_VERIFYCONTEXT))
      throw std::runtime_error("CryptAcquireContext failed");

    if (!CryptCreateHash(hProv, CALG_SHA1, 0, 0, &hHash))
      throw std::runtime_error("CryptCreateHash failed");

    if (!CryptHashData(hHash, (BYTE *)data.data(), data.size(), 0))
      throw std::runtime_error("CryptHashData failed");

    if (!CryptGetHashParam(hHash, HP_HASHVAL, rgbHash, &cbHash, 0))
      throw std::runtime_error("CryptGetHashParam failed");

    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);

    return std::vector<unsigned char>(rgbHash, rgbHash + cbHash);
  }

  static std::string base64Encode(const std::vector<unsigned char> &data) {
    static const char *chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string encoded;
    int val = 0, valb = -6;
    for (unsigned char c : data) {
      val = (val << 8) + c;
      valb += 8;
      while (valb >= 0) {
        encoded.push_back(chars[(val >> valb) & 0x3F]);
        valb -= 6;
      }
    }
    if (valb > -6)
      encoded.push_back(chars[((val << 8) >> (valb + 8)) & 0x3F]);
    while (encoded.size() % 4)
      encoded.push_back('=');
    return encoded;
  }

  static std::string generateAcceptKey(const std::string &clientKey) {
    std::string GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::string combined = clientKey + GUID;

    auto hash = sha1(combined);
    return base64Encode(hash);
  }

  static std::string getType(std::string req) {
    size_t typeBeg = req.find_first_of("::");
    std::string body = req.substr(typeBeg + 2);
    size_t typeEnd = body.find_first_of("::");
    std::string type = body.substr(0, typeEnd);
    std::cout << " parsed type : " << type << "\n";
    return type;
  }

  static std::string getWSKey(std::string req) {
    std::string keyHeader = "Sec-WebSocket-Key: ";
    size_t keyPos = req.find(keyHeader);
    std::string clientKey;

    if (keyPos != std::string::npos) {
      keyPos += keyHeader.size();
      size_t endPos = req.find("\r\n", keyPos);
      clientKey = req.substr(keyPos, endPos - keyPos);
      std::cout << "Client WebSocket Key: " << clientKey << "\n";
      return clientKey;
    }

    std::cout << "Could not WebSocket Key:\n";
    return "";
  }
};
