#include "hash.h"

// clang-format off
#include <windows.h>
#include <bcrypt.h>
// clang-format on

#include <iomanip>
#include <sstream>
#include <vector>


std::string sha256_file(const std::string &path) {
  HANDLE hFile = CreateFileA(path.c_str(), GENERIC_READ,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                             OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
  if (hFile == INVALID_HANDLE_VALUE)
    return "";

  BCRYPT_ALG_HANDLE hAlg = nullptr;
  BCRYPT_HASH_HANDLE hHash = nullptr;

  BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);

  DWORD hashObjSize = 0, dataSize = 0;
  BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH,
                    reinterpret_cast<PUCHAR>(&hashObjSize), sizeof(DWORD),
                    &dataSize, 0);

  std::vector<BYTE> hashObj(hashObjSize);
  BCryptCreateHash(hAlg, &hHash, hashObj.data(), hashObjSize, nullptr, 0, 0);

  const DWORD BUF = 65536;
  std::vector<BYTE> buf(BUF);
  DWORD nread = 0;
  while (ReadFile(hFile, buf.data(), BUF, &nread, nullptr) && nread > 0) {
    BCryptHashData(hHash, buf.data(), nread, 0);
  }
  CloseHandle(hFile);

  DWORD hashLen = 32;
  std::vector<BYTE> digest(hashLen);
  BCryptFinishHash(hHash, digest.data(), hashLen, 0);
  BCryptDestroyHash(hHash);
  BCryptCloseAlgorithmProvider(hAlg, 0);

  std::ostringstream oss;
  for (auto b : digest) {
    oss << std::hex << std::setw(2) << std::setfill('0') << (int)b;
  }
  return oss.str();
}
