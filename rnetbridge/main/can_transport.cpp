#include "can_transport.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "sdkconfig.h"
#include <algorithm>
#include <cstring>

#ifdef CONFIG_RNETBRIDGE_TRANSPORT_WLAN
#include "esp_tls.h"
#include "lwip/sockets.h"
#include "mbedtls/ssl.h"
#include <deque>
#include <fcntl.h>
#elif !defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#endif

namespace rnetbridge {
#ifdef CONFIG_RNETBRIDGE_TRANSPORT_WLAN
namespace {
constexpr size_t packet_size = 28;
uint64_t read_number(const uint8_t *bytes, size_t count) {
  uint64_t value = 0;
  for (size_t i = 0; i < count; ++i)
    value = (value << 8) | bytes[i];
  return value;
}
void write_number(uint8_t *bytes, uint64_t value, size_t count) {
  for (size_t i = 0; i < count; ++i)
    bytes[count - i - 1] = uint8_t(value >> (8 * i));
}
} // namespace
class WlanCanTransport final : public CanTransport {
public:
  ~WlanCanTransport() override { disconnect(); }
  void poll(int64_t now) override {
    if (!tls_) {
      if (now < retry_at_)
        return;
      retry_at_ = now + 2000;
      connect_gateway();
      return;
    }
    if (now - last_received_ > 250) {
      disconnect();
      return;
    }
    if (now - last_sent_ >= 50 && !send_packet(2, {})) {
      disconnect();
      return;
    }
    for (int i = 0; i < 64 && tls_; ++i) {
      // Always advance the nonblocking TLS state machine. A socket readiness
      // check cannot account for records already buffered inside TLS.
      const int count = esp_tls_conn_read(tls_, incoming_.data() + used_,
                                          packet_size - used_);
      if (count == ESP_TLS_ERR_SSL_WANT_READ ||
          count == ESP_TLS_ERR_SSL_WANT_WRITE)
        break;
      if (count <= 0) {
        disconnect();
        return;
      }
      used_ += size_t(count);
      if (used_ == packet_size) {
        used_ = 0;
        if (!accept_packet(esp_timer_get_time() / 1000)) {
          ESP_LOGW("can_transport",
                   "Invalid, expired or failed gateway record");
          disconnect();
          return;
        }
      }
    }
  }
  bool connected() const override { return tls_ && clock_known_; }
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
    if (!send_packet(1, frame)) {
      disconnect();
      return false;
    }
    return true;
  }

private:
  esp_tls_t *tls_ = nullptr;
  int fd_ = -1;
  std::array<uint8_t, 32> key_{};
  std::array<uint8_t, packet_size> incoming_{};
  size_t used_ = 0;
  std::deque<CanFrame> queue_;
  int64_t retry_at_ = 0, last_received_ = 0, last_sent_ = 0, offset_ = 0;
  uint64_t last_stamp_ = 0;
  bool clock_known_ = false;
  void disconnect() {
    if (tls_)
      esp_tls_conn_destroy(tls_);
    tls_ = nullptr;
    fd_ = -1;
    queue_.clear();
    used_ = 0;
    clock_known_ = false;
  }
  void connect_gateway() {
    const char *secret = CONFIG_RNETBRIDGE_GATEWAY_KEY;
    if (strlen(secret) != 64)
      return;
    for (size_t i = 0; i < key_.size(); ++i) {
      unsigned value = 0;
      if (sscanf(secret + i * 2, "%2x", &value) != 1)
        return;
      key_[i] = uint8_t(value);
    }
    const psk_hint_key_t psk{key_.data(), key_.size(), "rnetbridge"};
    static const int ciphers[] = {MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256, 0};
    esp_tls_cfg_t config{};
    config.psk_hint_key = &psk;
    config.timeout_ms = 1000;
    config.ciphersuites_list = ciphers;
    tls_ = esp_tls_init();
    if (!tls_)
      return;
    const auto host = CONFIG_RNETBRIDGE_GATEWAY_HOST;
    if (esp_tls_conn_new_sync(host, strlen(host),
                              CONFIG_RNETBRIDGE_GATEWAY_PORT, &config,
                              tls_) != 1) {
      disconnect();
      return;
    }
    if (esp_tls_get_conn_sockfd(tls_, &fd_) != ESP_OK) {
      disconnect();
      return;
    }
    const int flags = fcntl(fd_, F_GETFL, 0);
    if (flags < 0 || fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
      disconnect();
      return;
    }
    int enabled = 1;
    if (setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, &enabled, sizeof(enabled)) !=
        0) {
      disconnect();
      return;
    }
    last_received_ = esp_timer_get_time() / 1000;
    last_stamp_ = 0;
    if (!send_packet(2, {})) {
      disconnect();
      return;
    }
    ESP_LOGI("can_transport", "Authenticated CAN gateway connected");
  }
  bool send_packet(uint8_t kind, const CanFrame &frame) {
    std::array<uint8_t, packet_size> packet{};
    memcpy(packet.data(), "RBC2", 4);
    packet[4] = kind;
    packet[5] = (frame.extended ? 1 : 0) | (frame.remote ? 2 : 0);
    write_number(packet.data() + 6, frame.length, 2);
    write_number(packet.data() + 8, frame.id, 4);
    last_sent_ = esp_timer_get_time() / 1000;
    write_number(packet.data() + 12, uint64_t(last_sent_), 8);
    memcpy(packet.data() + 20, frame.data.data(), 8);
    return esp_tls_conn_write(tls_, packet.data(), packet.size()) ==
           int(packet.size());
  }
  bool accept_packet(int64_t now) {
    const auto *packet = incoming_.data();
    const auto stamp = read_number(packet + 12, 8);
    const auto length = read_number(packet + 6, 2);
    const auto id = read_number(packet + 8, 4);
    const uint8_t flags = packet[5], kind = packet[4];
    if (memcmp(packet, "RBC2", 4) || flags > 3 || length > 8 ||
        (kind != 1 && kind != 2 && kind != 3))
      return false;
    if (!clock_known_) {
      if (kind != 2)
        return false;
      offset_ = now - int64_t(stamp);
      clock_known_ = true;
    }
    const int64_t age = now - int64_t(stamp) - offset_;
    if (stamp < last_stamp_ || age > 250 || age < -50) {
      ESP_LOGW("can_transport", "Packet clock age=%lld, reversed=%d",
               (long long)age, stamp < last_stamp_);
      return false;
    }
    last_stamp_ = stamp;
    last_received_ = now;
    if (kind == 3) {
      ESP_LOGW("can_transport", "Gateway CAN error 0x%lx", (unsigned long)id);
      return false;
    }
    if (kind == 2) {
      return !flags && !length && !id && read_number(packet + 20, 8) == 0;
    }
    if (id > ((flags & 1) ? 0x1fffffffu : 0x7ffu) || queue_.size() >= 128)
      return false;
    CanFrame frame;
    frame.id = uint32_t(id);
    frame.length = uint8_t(length);
    frame.extended = flags & 1;
    frame.remote = flags & 2;
    memcpy(frame.data.data(), packet + 20, size_t(length));
    queue_.push_back(frame);
    return true;
  }
};
#elif !defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)
class DirectCanTransport final : public CanTransport {
public:
  DirectCanTransport() {
    queue_ = xQueueCreate(128, sizeof(CanFrame));
    ESP_ERROR_CHECK(queue_ ? ESP_OK : ESP_ERR_NO_MEM);
    twai_onchip_node_config_t config{};
    config.io_cfg.tx = GPIO_NUM_15;
    config.io_cfg.rx = GPIO_NUM_16;
    config.io_cfg.quanta_clk_out = config.io_cfg.bus_off_indicator =
        GPIO_NUM_NC;
    config.bit_timing.bitrate = 125000;
    config.tx_queue_depth = 16;
    ESP_ERROR_CHECK(twai_new_node_onchip(&config, &node_));
    twai_event_callbacks_t callbacks{};
    callbacks.on_rx_done = receive_callback;
    ESP_ERROR_CHECK(
        twai_node_register_event_callbacks(node_, &callbacks, this));
    ESP_ERROR_CHECK(twai_node_enable(node_));
  }
  void poll(int64_t) override {
    if (!connected() && !fault_)
      stop_on_fault();
  }
  bool connected() const override {
    twai_node_status_t status{};
    return !fault_ && !overflow_ &&
           twai_node_get_info(node_, &status, nullptr) == ESP_OK &&
           status.state != TWAI_ERROR_BUS_OFF;
  }
  bool receive(CanFrame &frame) override {
    return xQueueReceive(queue_, &frame, 0) == pdTRUE;
  }
  bool send(const CanFrame &frame) override {
    if (!connected())
      return false;
    tx_data_ = frame.data;
    tx_frame_ = {};
    tx_frame_.buffer = tx_data_.data();
    tx_frame_.buffer_len = frame.length;
    tx_frame_.header.id = frame.id;
    tx_frame_.header.dlc = frame.length;
    tx_frame_.header.ide = frame.extended;
    tx_frame_.header.rtr = frame.remote;
    if (twai_node_transmit(node_, &tx_frame_, 10) != ESP_OK ||
        twai_node_transmit_wait_all_done(node_, 20) != ESP_OK) {
      stop_on_fault();
      return false;
    }
    return true;
  }

private:
  bool fault_ = false;
  void stop_on_fault() {
    fault_ = true;
    twai_node_status_t status{};
    if (twai_node_get_info(node_, &status, nullptr) == ESP_OK &&
        status.state != TWAI_ERROR_BUS_OFF)
      ESP_ERROR_CHECK(twai_node_disable(node_));
    // Never recover with queued old joystick frames. Hardware recommissioning
    // must recreate the node and verify registration before another takeover.
    ESP_LOGW("can_transport",
             "Direct CAN stopped; restart required after bus fault");
  }
  twai_node_handle_t node_ = nullptr;
  QueueHandle_t queue_ = nullptr;
  twai_frame_t tx_frame_{};
  std::array<uint8_t, 8> tx_data_{};
  static bool receive_callback(twai_node_handle_t node,
                               const twai_rx_done_event_data_t *,
                               void *context) {
    auto *self = static_cast<DirectCanTransport *>(context);
    CanFrame packet;
    twai_frame_t frame{};
    frame.buffer = packet.data.data();
    frame.buffer_len = 8;
    BaseType_t woken = pdFALSE;
    if (twai_node_receive_from_isr(node, &frame) == ESP_OK &&
        frame.header.dlc <= 8) {
      packet.id = frame.header.id;
      packet.length = frame.header.dlc;
      packet.extended = frame.header.ide;
      packet.remote = frame.header.rtr;
      if (xQueueSendFromISR(self->queue_, &packet, &woken) != pdTRUE)
        self->overflow_ = true;
    }
    return woken == pdTRUE;
  }
  volatile bool overflow_ = false;
};
#endif
std::unique_ptr<CanTransport> make_dtls_can_transport();
std::unique_ptr<CanTransport> make_can_transport() {
#ifdef CONFIG_RNETBRIDGE_TRANSPORT_WLAN
  return std::make_unique<WlanCanTransport>();
#elif defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)
  return make_dtls_can_transport();
#else
  return std::make_unique<DirectCanTransport>();
#endif
}
} // namespace rnetbridge
