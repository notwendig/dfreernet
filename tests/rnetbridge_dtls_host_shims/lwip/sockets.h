#pragma once
#include <arpa/inet.h>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
// Two physical hosts can both bind INADDR_ANY:port. This loopback test uses
// two local addresses instead, without changing production firmware code.
inline int bind_test_peer(int fd, const sockaddr *addr, socklen_t len) {
  sockaddr_in local{};
  if (len != sizeof(local))
    return -1;
  std::memcpy(&local, addr, sizeof(local));
  inet_pton(AF_INET, "127.0.0.2", &local.sin_addr);
  return ::bind(fd, reinterpret_cast<sockaddr *>(&local), sizeof(local));
}
#define bind bind_test_peer
