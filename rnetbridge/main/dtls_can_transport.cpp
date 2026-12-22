#include "can_transport.hpp"
#include "sdkconfig.h"
#ifdef CONFIG_RNETBRIDGE_TRANSPORT_DTLS
#include "../core/datagram_wire.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "mbedtls/ssl.h"
#include "psa/crypto.h"
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <deque>
#include <fcntl.h>

namespace rnetbridge {
class DtlsCanTransport final : public CanTransport {
public:
  DtlsCanTransport() {
    mbedtls_ssl_init(&ssl_);
    mbedtls_ssl_config_init(&config_);
  }
  ~DtlsCanTransport() override { close_session(); }
  bool connected() const override { return established_ && wire_.ready(); }
  void poll(int64_t now) override {
    if (fd_ < 0) {
      if (now < retry_)
        return;
      retry_ = now + 2000;
      if (!start(now)) {
        close_session();
        return;
      }
    }
    if (!established_) {
      if (now - started_ > 5000) {
        close_session();
        return;
      }
      const int ret = mbedtls_ssl_handshake(&ssl_);
      if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        return;
      if (ret != 0) {
        close_session();
        return;
      }
      established_ = true;
      started_ = now;
      if (!write(DatagramWire::Heartbeat, {})) {
        close_session();
        return;
      }
      ESP_LOGI("can_transport", "DTLS handshake authenticated");
    }
    if (wire_.expired(now) || (!wire_.ready() && now - started_ > 250)) {
      close_session();
      return;
    }
    if (now - sent_ >= 50 && !write(DatagramWire::Heartbeat, {})) {
      close_session();
      return;
    }
    for (int i = 0; i < 64; ++i) {
      std::array<uint8_t, 33> packet{};
      const int ret = mbedtls_ssl_read(&ssl_, packet.data(), packet.size());
      if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        break;
      DatagramWire::Kind kind;
      CanFrame frame;
      if (ret <= 0 ||
          !wire_.accept(packet.data(), size_t(ret), esp_timer_get_time() / 1000,
                        kind, frame) ||
          queue_.size() >= 128) {
        close_session();
        return;
      }
      if (kind == DatagramWire::Frame)
        queue_.push_back(frame);
    }
  }
  bool receive(CanFrame &frame) override {
    if (queue_.empty())
      return false;
    frame = queue_.front();
    queue_.pop_front();
    return true;
  }
  bool send(const CanFrame &frame) override {
    if (!connected())
      return false;
    if (write(DatagramWire::Frame, frame))
      return true;
    close_session();
    return false;
  }

private:
  int fd_ = -1;
  mbedtls_ssl_context ssl_{};
  mbedtls_ssl_config config_{};
  DatagramWire wire_;
  std::deque<CanFrame> queue_;
  bool established_ = false;
  int64_t started_ = 0, sent_ = 0, retry_ = 0, timer_start_ = 0;
  uint32_t timer_intermediate_ = 0, timer_final_ = 0;
  void close_session() {
    if (fd_ >= 0)
      close(fd_);
    fd_ = -1;
    mbedtls_ssl_free(&ssl_);
    mbedtls_ssl_config_free(&config_);
    mbedtls_ssl_init(&ssl_);
    mbedtls_ssl_config_init(&config_);
    established_ = false;
    wire_ = {};
    queue_.clear();
    timer_final_ = 0;
    retry_ = esp_timer_get_time() / 1000 + 2000;
  }
  static int transmit(void *ctx, const unsigned char *p, size_t n) {
    auto *self = static_cast<DtlsCanTransport *>(ctx);
    const int ret = ::send(self->fd_, p, n, 0);
    if (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
      return MBEDTLS_ERR_SSL_WANT_WRITE;
    return ret < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : ret;
  }
  static int receive_bytes(void *ctx, unsigned char *p, size_t n) {
    auto *self = static_cast<DtlsCanTransport *>(ctx);
    const int ret = recv(self->fd_, p, n, 0);
    if (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
      return MBEDTLS_ERR_SSL_WANT_READ;
    return ret < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : ret;
  }
  static void set_timer(void *ctx, uint32_t intermediate, uint32_t final) {
    auto *self = static_cast<DtlsCanTransport *>(ctx);
    self->timer_start_ = esp_timer_get_time() / 1000;
    self->timer_intermediate_ = intermediate;
    self->timer_final_ = final;
  }
  static int get_timer(void *ctx) {
    auto *self = static_cast<DtlsCanTransport *>(ctx);
    if (!self->timer_final_)
      return -1;
    const auto elapsed = esp_timer_get_time() / 1000 - self->timer_start_;
    return elapsed >= self->timer_final_          ? 2
           : elapsed >= self->timer_intermediate_ ? 1
                                                  : 0;
  }
  bool start(int64_t now) {
    std::array<uint8_t, 32> key{};
    const char *secret = CONFIG_RNETBRIDGE_GATEWAY_KEY;
    if (strlen(secret) != 64 || psa_crypto_init() != PSA_SUCCESS)
      return false;
    for (size_t i = 0; i < key.size(); ++i) {
      if (!isxdigit(static_cast<unsigned char>(secret[i * 2])) ||
          !isxdigit(static_cast<unsigned char>(secret[i * 2 + 1])))
        return false;
      unsigned value;
      if (sscanf(secret + i * 2, "%2x", &value) != 1)
        return false;
      key[i] = uint8_t(value);
    }
    if (mbedtls_ssl_config_defaults(&config_, MBEDTLS_SSL_IS_CLIENT,
                                    MBEDTLS_SSL_TRANSPORT_DATAGRAM,
                                    MBEDTLS_SSL_PRESET_DEFAULT) != 0)
      return false;
    static const int suites[] = {MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256, 0};
    mbedtls_ssl_conf_ciphersuites(&config_, suites);
    mbedtls_ssl_conf_min_tls_version(&config_, MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_max_tls_version(&config_, MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_handshake_timeout(&config_, 250, 2000);
    const unsigned char identity[] = "rnetbridge";
    if (mbedtls_ssl_conf_psk(&config_, key.data(), key.size(), identity,
                             sizeof(identity) - 1) != 0 ||
        mbedtls_ssl_setup(&ssl_, &config_) != 0)
      return false;
    fd_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd_ < 0)
      return false;
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(CONFIG_RNETBRIDGE_DTLS_PORT);
    sockaddr_in peer{};
    peer.sin_family = AF_INET;
    peer.sin_port = htons(CONFIG_RNETBRIDGE_DTLS_PORT);
    if (inet_pton(AF_INET, CONFIG_RNETBRIDGE_GATEWAY_HOST, &peer.sin_addr) !=
            1 ||
        bind(fd_, reinterpret_cast<sockaddr *>(&local), sizeof(local)) != 0 ||
        connect(fd_, reinterpret_cast<sockaddr *>(&peer), sizeof(peer)) != 0 ||
        fcntl(fd_, F_SETFL, O_NONBLOCK) < 0)
      return false;
    mbedtls_ssl_set_bio(&ssl_, this, transmit, receive_bytes, nullptr);
    mbedtls_ssl_set_timer_cb(&ssl_, this, set_timer, get_timer);
    mbedtls_ssl_set_mtu(&ssl_, 1200);
    started_ = now;
    return true;
  }
  bool write(DatagramWire::Kind kind, const CanFrame &frame) {
    sent_ = esp_timer_get_time() / 1000;
    const auto p = wire_.encode(kind, frame, sent_);
    return !memcmp(p.data(), "RBC3", 4) &&
           mbedtls_ssl_write(&ssl_, p.data(), p.size()) == int(p.size());
  }
};
std::unique_ptr<CanTransport> make_dtls_can_transport() {
  return std::make_unique<DtlsCanTransport>();
}
} // namespace rnetbridge
#endif
