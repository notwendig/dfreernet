// Single configured peer, DTLS 1.2 PSK. SocketCAN is opened only after an
// authenticated application heartbeat. No enrollment or motion logic lives
// here.
#include "../core/datagram_wire.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <memory>
#include <net/if.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

using namespace rnetbridge;
namespace {
volatile sig_atomic_t running = 1;
void stop(int) { running = 0; }
int64_t now_ms() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}
struct Fd {
  int fd = -1;
  ~Fd() {
    if (fd >= 0)
      close(fd);
  }
};
std::array<unsigned char, 32> key{};
unsigned psk(SSL *, const char *identity, unsigned char *out, unsigned max) {
  if (!identity || strcmp(identity, "rnetbridge") || max < key.size())
    return 0;
  memcpy(out, key.data(), key.size());
  return key.size();
}
struct Options {
  std::string bind = "192.168.77.3", peer, interface = "can0", key_file;
  int port = 39021, memory_fd = -1;
};
void check_latency(const std::string &interface) {
  const auto module = std::filesystem::path("/sys/class/net") / interface /
                      "device/driver/module";
  if (!std::filesystem::exists(module) ||
      std::filesystem::canonical(module).filename() != "waveusbcan_b")
    return;
  int interval = 0;
  std::ifstream(module / "parameters/poll_interval_ms") >> interval;
  if (interval < 1 || interval > 2)
    throw std::runtime_error("USB-CAN requires poll_interval_ms=1");
}
void load_key(const std::string &path) {
  struct stat st{};
  if (stat(path.c_str(), &st) || !S_ISREG(st.st_mode) || (st.st_mode & 077) ||
      st.st_uid != geteuid())
    throw std::runtime_error(
        "Key must be an owned regular file with mode 0600");
  std::string hex, extra;
  std::ifstream file(path);
  file >> hex >> extra;
  if (hex.size() != 64 || !extra.empty() ||
      hex.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
    throw std::runtime_error("Key must contain exactly 64 hexadecimal digits");
  for (size_t i = 0; i < key.size(); ++i)
    key[i] = std::stoul(hex.substr(i * 2, 2), nullptr, 16);
}
bool want(SSL *ssl, int ret) {
  const int e = SSL_get_error(ssl, ret);
  return e == SSL_ERROR_WANT_READ || e == SSL_ERROR_WANT_WRITE;
}
void nonblock(int fd) {
  const int flags = fcntl(fd, F_GETFL);
  if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
    throw std::runtime_error("Cannot set nonblocking socket");
}
int can_open(const Options &o) {
  if (o.memory_fd >= 0) {
    const int fd = dup(o.memory_fd);
    if (fd < 0)
      throw std::runtime_error("Cannot duplicate memory-CAN socket");
    return fd;
  }
  check_latency(o.interface);
  Fd fd{socket(PF_CAN, SOCK_RAW, CAN_RAW)};
  if (fd.fd < 0)
    throw std::runtime_error("Cannot open SocketCAN");
  int own = 0;
  can_err_mask_t errors = CAN_ERR_MASK;
  sockaddr_can addr{};
  addr.can_family = AF_CAN;
  addr.can_ifindex = if_nametoindex(o.interface.c_str());
  if (!addr.can_ifindex ||
      setsockopt(fd.fd, SOL_CAN_RAW, CAN_RAW_RECV_OWN_MSGS, &own,
                 sizeof(own)) ||
      setsockopt(fd.fd, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, &errors,
                 sizeof(errors)) ||
      bind(fd.fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)))
    throw std::runtime_error("Cannot configure SocketCAN");
  const int result = fd.fd;
  fd.fd = -1;
  return result;
}
void session(SSL_CTX *ctx, const Options &o) {
  Fd udp{socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)};
  if (udp.fd < 0)
    throw std::runtime_error("Cannot open UDP");
  sockaddr_in local{}, peer{};
  local.sin_family = peer.sin_family = AF_INET;
  local.sin_port = peer.sin_port = htons(o.port);
  if (inet_pton(AF_INET, o.bind.c_str(), &local.sin_addr) != 1 ||
      inet_pton(AF_INET, o.peer.c_str(), &peer.sin_addr) != 1 ||
      bind(udp.fd, reinterpret_cast<sockaddr *>(&local), sizeof(local)) ||
      connect(udp.fd, reinterpret_cast<sockaddr *>(&peer), sizeof(peer)))
    throw std::runtime_error("Cannot bind/connect configured UDP endpoints");
  nonblock(udp.fd);
  std::unique_ptr<SSL, decltype(&SSL_free)> ssl(SSL_new(ctx), SSL_free);
  if (!ssl)
    throw std::runtime_error("Cannot allocate DTLS session");
  BIO *bio = BIO_new_dgram(udp.fd, BIO_NOCLOSE);
  if (!bio)
    throw std::runtime_error("Cannot allocate DTLS BIO");
  BIO_ctrl(bio, BIO_CTRL_DGRAM_SET_CONNECTED, 0, &peer);
  SSL_set_bio(ssl.get(), bio, bio);
  SSL_set_options(ssl.get(), SSL_OP_NO_QUERY_MTU | SSL_OP_NO_RENEGOTIATION);
  SSL_set_mtu(ssl.get(), 1200);
  const auto started = now_ms();
  while (running) {
    ERR_clear_error();
    const int ret = SSL_accept(ssl.get());
    if (ret == 1)
      break;
    if (!want(ssl.get(), ret) || now_ms() - started > 5000)
      return;
    DTLSv1_handle_timeout(ssl.get());
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  if (!running)
    return;
  std::cerr << "DTLS peer authenticated\n";
  DatagramWire wire;
  Fd can;
  int64_t sent = 0, established = now_ms();
  auto write_packet = [&](DatagramWire::Kind kind, const CanFrame &f) {
    sent = now_ms();
    const auto packet = wire.encode(kind, f, sent);
    ERR_clear_error();
    return !memcmp(packet.data(), "RBC3", 4) &&
           SSL_write(ssl.get(), packet.data(), packet.size()) ==
               int(packet.size());
  };
  while (running) {
    const auto now = now_ms();
    if (wire.expired(now) || (!wire.ready() && now - established > 250))
      return;
    if (now - sent >= 50 && !write_packet(DatagramWire::Heartbeat, {}))
      return;
    for (int batch = 0; batch < 64; ++batch) {
      std::array<uint8_t, 33> packet{};
      ERR_clear_error();
      const int ret = SSL_read(ssl.get(), packet.data(), packet.size());
      if (ret <= 0) {
        if (want(ssl.get(), ret))
          break;
        return;
      }
      DatagramWire::Kind kind;
      CanFrame f;
      if (!wire.accept(packet.data(), size_t(ret), now_ms(), kind, f)) {
        std::cerr
            << "Invalid, stale or discontinuous datagram; session closed\n";
        return;
      }
      if (can.fd < 0) {
        can.fd = can_open(o);
        nonblock(can.fd);
        std::cerr << (o.memory_fd >= 0 ? "Memory-CAN active (no physical CAN)\n"
                                       : "SocketCAN active\n");
      }
      if (kind == DatagramWire::Frame) {
        if (o.memory_fd < 0 && f.id == 0x00c && !f.remote && !f.length)
          check_latency(o.interface);
        can_frame raw{};
        raw.can_id = f.id | (f.extended ? CAN_EFF_FLAG : 0) |
                     (f.remote ? CAN_RTR_FLAG : 0);
        raw.len = f.length;
        memcpy(raw.data, f.data.data(), 8);
        if (send(can.fd, &raw, sizeof(raw), MSG_DONTWAIT) != sizeof(raw))
          return;
      }
    }
    for (int batch = 0; can.fd >= 0 && batch < 64; ++batch) {
      can_frame raw{};
      const auto count =
          recv(can.fd, &raw, sizeof(raw), MSG_DONTWAIT | MSG_TRUNC);
      if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
        break;
      if (count != sizeof(raw) || raw.len > 8)
        return;
      if (raw.can_id & CAN_ERR_FLAG) {
        write_packet(DatagramWire::Error, {});
        return;
      }
      if (o.memory_fd < 0 && raw.can_id == 0x00c && !raw.len)
        check_latency(o.interface);
      CanFrame f;
      f.id = raw.can_id &
             (raw.can_id & CAN_EFF_FLAG ? CAN_EFF_MASK : CAN_SFF_MASK);
      f.extended = raw.can_id & CAN_EFF_FLAG;
      f.remote = raw.can_id & CAN_RTR_FLAG;
      f.length = raw.len;
      memcpy(f.data.data(), raw.data, 8);
      if (!write_packet(DatagramWire::Frame, f))
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}
} // namespace
int main(int argc, char **argv) {
  try {
    Options o;
    for (int i = 1; i < argc; ++i) {
      std::string arg = argv[i];
      if (arg == "--help") {
        std::cout << "rnetbridge_dtls_gateway --peer IPv4 --key-file FILE "
                     "[--bind IPv4] [--port 39021] [--interface can0]\n"
                     "Both endpoints use the same fixed UDP port. --memory-fd "
                     "FD is for isolated tests.\n";
        return 0;
      }
      if (++i >= argc)
        throw std::runtime_error("Missing option value");
      const std::string value = argv[i];
      if (arg == "--peer")
        o.peer = value;
      else if (arg == "--bind")
        o.bind = value;
      else if (arg == "--key-file")
        o.key_file = value;
      else if (arg == "--interface")
        o.interface = value;
      else if (arg == "--port" || arg == "--memory-fd") {
        size_t used = 0;
        const int n = std::stoi(value, &used);
        if (used != value.size() || n < 0 ||
            (arg == "--port" && (n < 1024 || n > 65535)))
          throw std::runtime_error("Invalid numeric option");
        if (arg == "--port")
          o.port = n;
        else
          o.memory_fd = n;
      } else
        throw std::runtime_error("Unknown option");
    }
    if (o.peer.empty() || o.key_file.empty() || o.interface.empty() ||
        o.interface.size() >= IFNAMSIZ ||
        o.interface.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMN"
                                      "OPQRSTUVWXYZ0123456789_.-") !=
            std::string::npos)
      throw std::runtime_error(
          "Require --peer IPv4, --key-file FILE and a valid interface");
    load_key(o.key_file);
    Fd lock;
    if (o.memory_fd < 0) {
      check_latency(o.interface);
      const auto path = "/tmp/rnet-socketcan-" + std::to_string(getuid()) +
                        "-" + o.interface + ".lock";
      lock.fd =
          open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
      if (lock.fd < 0 || flock(lock.fd, LOCK_EX | LOCK_NB))
        throw std::runtime_error("CAN gateway already owned");
    }
    std::unique_ptr<SSL_CTX, decltype(&SSL_CTX_free)> ctx(
        SSL_CTX_new(DTLS_server_method()), SSL_CTX_free);
    if (!ctx || !SSL_CTX_set_min_proto_version(ctx.get(), DTLS1_2_VERSION) ||
        !SSL_CTX_set_max_proto_version(ctx.get(), DTLS1_2_VERSION) ||
        !SSL_CTX_set_cipher_list(ctx.get(), "PSK-AES128-GCM-SHA256"))
      throw std::runtime_error("Cannot configure DTLS 1.2 PSK");
    SSL_CTX_set_psk_server_callback(ctx.get(), psk);
    SSL_CTX_set_session_cache_mode(ctx.get(), SSL_SESS_CACHE_OFF);
    SSL_CTX_set_options(ctx.get(), SSL_OP_NO_TICKET | SSL_OP_NO_RENEGOTIATION);
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    while (running)
      session(ctx.get(), o);
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 2;
  }
}
