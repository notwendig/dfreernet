#include "../core/bgm.hpp"
#include "can_transport.hpp"
#include "registration.hpp"
#include "ui_metadata.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
#include "enrollment_profile.generated.hpp"
#endif
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
#include "ble_service.h"
#endif
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace {
constexpr char tag[] = "rnetbridge";
std::atomic<unsigned> received{0}, dropped{0};
std::atomic<bool> control_ready{false};
std::atomic<bool> transport_connected{false}, registration_ready{false};
std::atomic<const char *> registration_status{"Waiting for transport"};
#ifdef CONFIG_RNETBRIDGE_WIFI_STATION
void wifi_event(void *, esp_event_base_t base, int32_t event, void *data) {
  if (base == WIFI_EVENT && event == WIFI_EVENT_STA_DISCONNECTED) {
    const auto *disconnected =
        static_cast<wifi_event_sta_disconnected_t *>(data);
    ESP_LOGW(tag, "Wi-Fi disconnected from %s (reason %u)",
             CONFIG_RNETBRIDGE_SSID,
             static_cast<unsigned>(disconnected->reason));
  }
  if (base == WIFI_EVENT &&
      (event == WIFI_EVENT_STA_START || event == WIFI_EVENT_STA_DISCONNECTED)) {
    const esp_err_t result = esp_wifi_connect();
    if (result != ESP_OK)
      ESP_LOGW(tag, "Wi-Fi connection request failed: %s",
               esp_err_to_name(result));
  }
  if (base == IP_EVENT && event == IP_EVENT_STA_GOT_IP) {
    const auto *ip = static_cast<ip_event_got_ip_t *>(data);
    ESP_LOGI(tag, "Connected to %s; status at http://" IPSTR "/api/status",
             CONFIG_RNETBRIDGE_SSID, IP2STR(&ip->ip_info.ip));
  }
}
#endif

esp_err_t status(httpd_req_t *request) {
  char json[640];
#ifdef CONFIG_RNETBRIDGE_TRANSPORT_DTLS
  const char *transport_name = "dtls-udp";
#elif defined(CONFIG_RNETBRIDGE_TRANSPORT_WLAN)
  const char *transport_name = "wlan";
#else
  const char *transport_name = "can1";
#endif
  snprintf(
      json, sizeof(json),
      "{\"project\":\"rnetbridge\",\"version\":\"0.3.0\",\"transport\":\"%s\","
      "\"transport_connected\":%s,\"bitrate\":125000,\"received\":%u,"
      "\"dropped\":%u,"
      "\"bgm_registration_ready\":%s,\"registration_status\":\"%s\","
      "\"bgm_control_ready\":%s,\"ble_active\":%s,\"uptime_ms\":%lld}",
      transport_name, transport_connected.load() ? "true" : "false",
      received.load(), dropped.load(),
      registration_ready.load() ? "true" : "false", registration_status.load(),
      control_ready.load() ? "true" : "false",
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
      rnetbridge_ble_radio_active() ? "true" : "false",
#else
      "false",
#endif
      static_cast<long long>(esp_timer_get_time() / 1000));
  httpd_resp_set_type(request, "application/json");
  return httpd_resp_sendstr(request, json);
}

void can_bridge(void *) {
  auto transport = rnetbridge::make_can_transport();
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
  rnetbridge::Registration registration(rnetbridge::enrollment_profile,
                                        *transport);
  nvs_handle_t registration_store;
  ESP_ERROR_CHECK(nvs_open("rnet_startup", NVS_READWRITE, &registration_store));
  uint8_t persisted_restart = 0;
  const auto stored =
      nvs_get_u8(registration_store, "restart_pending", &persisted_restart);
  ESP_ERROR_CHECK(stored == ESP_ERR_NVS_NOT_FOUND ? ESP_OK : stored);
  if (persisted_restart)
    registration.requireRestart();
#endif
  rnetbridge::UiMetadata ui(
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
      rnetbridge::ui_configuration_json
#else
      "{}"
#endif
  );
  rnetbridge::Bgm bridge_bgm(*transport, ui.config());
  int64_t last_metadata = -1000;
  for (;;) {
    const int64_t now = esp_timer_get_time() / 1000;
    transport->poll(now);
    transport_connected = transport->connected();
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
#if (defined(CONFIG_RNETBRIDGE_TRANSPORT_WLAN) ||                              \
     defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)) &&                             \
    defined(CONFIG_RNETBRIDGE_BLE_ENABLED)
    if (registration.ready() || !rnetbridge_ble_radio_active())
#endif
      registration.tick(esp_timer_get_time() / 1000);
#endif
    rnetbridge::CanFrame frame;
    for (int batch = 0; batch < 128 && transport->receive(frame); ++batch) {
      ++received;
      bridge_bgm.receive(frame, esp_timer_get_time() / 1000);
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
#if (defined(CONFIG_RNETBRIDGE_TRANSPORT_WLAN) ||                              \
     defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)) &&                             \
    defined(CONFIG_RNETBRIDGE_BLE_ENABLED)
      const bool boot_event =
          (frame.id == 0x00c && !frame.remote && !frame.length) ||
          (frame.id == 0 && !frame.remote && !frame.length) ||
          (frame.id == 2 && frame.remote && !frame.extended);
      if (boot_event || registration.ready() || !rnetbridge_ble_radio_active())
#endif
        registration.receive(frame, esp_timer_get_time() / 1000);
#endif
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
      if (!frame.remote)
        rnetbridge_ble_can(frame.id, frame.data.data(), frame.length);
#endif
    }
#ifdef CONFIG_RNETBRIDGE_REGISTRATION_ENABLED
    registration_ready = registration.ready();
    registration_status = registration.status();
    const uint8_t pending_restart = registration.restartBarrier() ? 1 : 0;
    if (pending_restart != persisted_restart) {
      ESP_ERROR_CHECK(
          nvs_set_u8(registration_store, "restart_pending", pending_restart));
      ESP_ERROR_CHECK(nvs_commit(registration_store));
      persisted_restart = pending_restart;
    }
#endif
    const int64_t current = esp_timer_get_time() / 1000;
#ifndef CONFIG_RNETBRIDGE_BLE_ENABLED
    bridge_bgm.tick(registration_ready.load(), current);
#endif
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
#if (defined(CONFIG_RNETBRIDGE_TRANSPORT_WLAN) ||                              \
     defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)) &&                             \
    defined(CONFIG_RNETBRIDGE_REGISTRATION_ENABLED)
    rnetbridge_ble_set_enabled(registration_ready.load());
#else
    rnetbridge_ble_set_enabled(true);
#endif
    uint32_t epoch = 0;
    const bool authenticated = rnetbridge_ble_session(&epoch);
    bridge_bgm.session(authenticated, epoch, current);
    bridge_bgm.tick(registration_ready.load(), current);
    rnetbridge_bgm_command command;
    while (rnetbridge_ble_command(&command))
      bridge_bgm.command(command, esp_timer_get_time() / 1000);
    bridge_bgm.tick(registration_ready.load(), esp_timer_get_time() / 1000);
    const auto control = bridge_bgm.status(esp_timer_get_time() / 1000);
    if (rnetbridge_ble_radio_active() && current - last_metadata >= 500) {
      last_metadata = current;
      const auto metadata =
          ui.json(bridge_bgm, current, registration_status.load());
      rnetbridge_ble_control_update(control.data(), bridge_bgm.revision(),
                                    metadata.c_str());
    } else
      rnetbridge_ble_control_update(control.data(), bridge_bgm.revision(),
                                    nullptr);
#endif
    control_ready = bridge_bgm.available(esp_timer_get_time() / 1000);
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
    rnetbridge_ble_update(transport_connected ? 0 : -1, received.load(),
                          dropped.load());
#endif
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

} // namespace

#ifdef CONFIG_RNETBRIDGE_WIFI_ENABLED
static void start_wifi() {
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
#ifdef CONFIG_RNETBRIDGE_WIFI_STATION
  constexpr size_t minimum_password_length = 8;
#else
  constexpr size_t minimum_password_length = 12;
#endif
  if (strlen(CONFIG_RNETBRIDGE_PASSWORD) < minimum_password_length ||
      strlen(CONFIG_RNETBRIDGE_PASSWORD) > 63 ||
      strlen(CONFIG_RNETBRIDGE_SSID) == 0 ||
      strlen(CONFIG_RNETBRIDGE_SSID) > 32) {
    ESP_LOGE(tag, "Configure Wi-Fi SSID and password with menuconfig");
    return;
  }
#ifdef CONFIG_RNETBRIDGE_WIFI_STATION
  ESP_ERROR_CHECK(esp_netif_create_default_wifi_sta() ? ESP_OK : ESP_FAIL);
#else
  ESP_ERROR_CHECK(esp_netif_create_default_wifi_ap() ? ESP_OK : ESP_FAIL);
#endif
  wifi_init_config_t wifi_init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&wifi_init));
  wifi_config_t wifi{};
#ifdef CONFIG_RNETBRIDGE_WIFI_STATION
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                             wifi_event, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                             wifi_event, nullptr));
  memcpy(wifi.sta.ssid, CONFIG_RNETBRIDGE_SSID, strlen(CONFIG_RNETBRIDGE_SSID));
  memcpy(wifi.sta.password, CONFIG_RNETBRIDGE_PASSWORD,
         strlen(CONFIG_RNETBRIDGE_PASSWORD));
  wifi.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
  wifi.sta.pmf_cfg.capable = true;
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi));
#else
  memcpy(wifi.ap.ssid, CONFIG_RNETBRIDGE_SSID, strlen(CONFIG_RNETBRIDGE_SSID));
  wifi.ap.ssid_len = strlen(CONFIG_RNETBRIDGE_SSID);
  memcpy(wifi.ap.password, CONFIG_RNETBRIDGE_PASSWORD,
         strlen(CONFIG_RNETBRIDGE_PASSWORD));
  wifi.ap.authmode = WIFI_AUTH_WPA2_PSK;
  wifi.ap.max_connection = 1;
  wifi.ap.channel = 1;
  wifi.ap.pmf_cfg.capable = true;
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
#endif
  ESP_ERROR_CHECK(esp_wifi_start());
#if defined(CONFIG_RNETBRIDGE_TRANSPORT_WLAN) ||                               \
    defined(CONFIG_RNETBRIDGE_TRANSPORT_DTLS)
  // Registration arbitration cannot wait for the next AP beacon interval.
  ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
#endif
}

#endif

extern "C" void app_main() {
  ESP_ERROR_CHECK(nvs_flash_init());
#ifdef CONFIG_RNETBRIDGE_BLE_ENABLED
  ESP_ERROR_CHECK(rnetbridge_ble_manager_init());
#endif
  // The permanent CAN+BLE version does not require an access point or PC.
#ifdef CONFIG_RNETBRIDGE_WIFI_ENABLED
  start_wifi();

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t server = nullptr;
  ESP_ERROR_CHECK(httpd_start(&server, &config));
  httpd_uri_t endpoint{};
  endpoint.uri = "/api/status";
  endpoint.method = HTTP_GET;
  endpoint.handler = status;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &endpoint));
#endif
#ifdef CONFIG_FREERTOS_UNICORE
  constexpr BaseType_t can_core = 0;
#else
  constexpr BaseType_t can_core = 1;
#endif
  if (xTaskCreatePinnedToCore(can_bridge, "can_bridge", 16384, nullptr, 10,
                              nullptr, can_core) != pdPASS) {
    ESP_LOGE(tag, "Cannot start CAN task");
    esp_restart();
  }
#ifdef CONFIG_RNETBRIDGE_WIFI_STATION
  ESP_LOGI(tag, "USB/WLAN application ready; waiting for DHCP on %s",
           CONFIG_RNETBRIDGE_SSID);
#else
  ESP_LOGI(
      tag,
      "USB/WLAN application ready; status at http://192.168.4.1/api/status");
#endif
}
