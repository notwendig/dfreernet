#include "ble_service.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs.h"
#include "psa/crypto.h"
#include "sdkconfig.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#define UUID(suffix)                                                           \
  BLE_UUID128_INIT(suffix, 0x30, 0xa8, 0x8b, 0xf8, 0x13, 0x43, 0xb7, 0x1b,     \
                   0x4e, 0xe2, 0x67, 0xc0, 0x9c, 0x18, 0x32)
static const ble_uuid128_t service_uuid = UUID(0x00);
static const ble_uuid128_t uuids[] = {UUID(0x01), UUID(0x02), UUID(0x03),
                                      UUID(0x04), UUID(0x05), UUID(0x06),
                                      UUID(0x07)};
static const char *tag = "rnetbridge_ble";
static uint8_t key[16], challenge[16], server_tag[16];
static psa_key_id_t mac_key;
static uint8_t address_type;
static uint16_t connection = BLE_HS_CONN_HANDLE_NONE;
static uint16_t handles[7];
static struct ble_npl_callout timer;
static _Atomic bool authenticated;
static _Atomic bool radio_desired, radio_active;
static _Atomic uint32_t connection_epoch = 1;
static QueueHandle_t commands;
static uint8_t control_state[8] = {1, 0, 1, 20};
static uint32_t control_revision, published_revision;
static char control_metadata[4096] = "{}";
static char metadata[4096] = "{}";
static _Atomic bool metadata_refresh;
static unsigned failures;
static uint32_t sequence, generation = 1;
static int64_t auth_deadline;
static portMUX_TYPE snapshot_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t snapshot[20], last_can[20];
static uint32_t can_revision, notified_revision;
static bool have_can;
static unsigned tick_count;
static uint16_t metadata_message;
static size_t metadata_offset;
static bool metadata_pending, metadata_subscribed;
void ble_store_config_init(void);
static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
static void put32(uint8_t *out, uint32_t value) {
  for (unsigned i = 0; i < 4; ++i)
    out[i] = value >> (8 * i);
}
static uint32_t get32(const uint8_t *in) {
  uint32_t value = 0;
  for (unsigned i = 0; i < 4; ++i)
    value |= (uint32_t)in[i] << (8 * i);
  return value;
}
void rnetbridge_ble_update(int can_state, uint32_t received, uint32_t dropped) {
  uint8_t value[20] = {1, 0, 1, (uint8_t)can_state};
  value[1] = can_state >= 0 ? 1 : 0;
  put32(value + 4, received);
  put32(value + 8, dropped);
  uint64_t uptime = esp_timer_get_time() / 1000;
  for (unsigned i = 0; i < 8; ++i)
    value[12 + i] = uptime >> (8 * i);
  portENTER_CRITICAL(&snapshot_lock);
  memcpy(snapshot, value, sizeof(value));
  portEXIT_CRITICAL(&snapshot_lock);
}
void rnetbridge_ble_can(uint32_t identifier, const uint8_t *data,
                        uint8_t length) {
  if (length > 8)
    return;
  uint8_t value[20] = {'R', 'N', 'C', '1', 3, length};
  put32(value + 6, identifier);
  memcpy(value + 10, data, length);
  portENTER_CRITICAL(&snapshot_lock);
  memcpy(last_can, value, sizeof(value));
  have_can = true;
  ++can_revision;
  portEXIT_CRITICAL(&snapshot_lock);
}
static bool mac(const char *domain, const uint8_t *payload, size_t length,
                uint8_t result[32]) {
  uint8_t input[96];
  const size_t domain_length = strlen(domain);
  if (domain_length + sizeof(challenge) + length > sizeof(input))
    return false;
  memcpy(input, domain, domain_length);
  memcpy(input + domain_length, challenge, sizeof(challenge));
  if (length)
    memcpy(input + domain_length + sizeof(challenge), payload, length);
  size_t result_length = 0;
  return psa_mac_compute(mac_key, PSA_ALG_HMAC(PSA_ALG_SHA_256), input,
                         domain_length + sizeof(challenge) + length, result, 32,
                         &result_length) == PSA_SUCCESS &&
         result_length == 32;
}
static bool equal_tag(const uint8_t *a, const uint8_t *b, size_t size) {
  unsigned difference = 0;
  for (size_t i = 0; i < size; ++i)
    difference |= a[i] ^ b[i];
  return difference == 0;
}
static int reject_auth(void) {
  if (++failures >= 3) {
    authenticated = false;
    ble_gap_terminate(connection, BLE_ERR_REM_USER_CONN_TERM);
  }
  return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
}
static bool secured(void) {
  struct ble_gap_conn_desc desc;
  return connection != BLE_HS_CONN_HANDLE_NONE &&
         ble_gap_conn_find(connection, &desc) == 0 &&
         desc.sec_state.encrypted && desc.sec_state.authenticated;
}
void rnetbridge_ble_control_update(const uint8_t state[8], uint32_t revision,
                                   const char *json) {
  portENTER_CRITICAL(&snapshot_lock);
  memcpy(control_state, state, 8);
  control_revision = revision;
  if (json && strlen(json) < sizeof(control_metadata)) {
    memcpy(control_metadata, json, strlen(json) + 1);
    metadata_refresh = true;
  }
  portEXIT_CRITICAL(&snapshot_lock);
}
bool rnetbridge_ble_session(uint32_t *epoch) {
  *epoch = atomic_load(&connection_epoch);
  return atomic_load(&radio_active) && atomic_load(&radio_desired) &&
         atomic_load(&authenticated);
}
bool rnetbridge_ble_command(rnetbridge_bgm_command *value) {
  return commands && xQueueReceive(commands, value, 0) == pdTRUE;
}
static void bgm_status(uint8_t value[20]) {
  memset(value, 0, 20);
  portENTER_CRITICAL(&snapshot_lock);
  memcpy(value, control_state, 8);
  uint32_t revision = control_revision;
  portEXIT_CRITICAL(&snapshot_lock);
  if (revision != published_revision) {
    published_revision = revision;
    ++generation;
  }
  if (authenticated)
    value[1] |= 64;
  put32(value + 8, now_ms());
  put32(value + 12, generation);
  put32(value + 16, sequence);
}
static int command(const uint8_t *value, size_t length) {
  if (!radio_desired || !authenticated || length < 18 || length > 20)
    return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
  const size_t payload = length - 8;
  uint8_t expected[32];
  if (!mac("dfreernet.bgmble.command.v1", value, payload, expected))
    return BLE_ATT_ERR_UNLIKELY;
  if (!equal_tag(expected, value + payload, 8))
    return reject_auth();
  const uint8_t op = value[0];
  const size_t required = op == 8 ? 12 : (op == 5 || op == 10) ? 11 : 10;
  if (op < 1 || op > 10 || payload != required)
    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  uint32_t seq = get32(value + 1);
  uint32_t tick = value[5] | (uint32_t)value[6] << 8 | (uint32_t)value[7] << 16;
  uint16_t gen = value[8] | (uint16_t)value[9] << 8;
  if (!seq || seq <= sequence || gen != (generation & 0xffff) ||
      ((now_ms() - tick) & 0xffffff) > 200)
    return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
  if (op == 8) {
    const int x = (int8_t)value[10], y = (int8_t)value[11];
    if (x < -100 || x > 100 || y < -100 || y > 100 || x * x + y * y > 10201)
      return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
  }
  if (op == 5 && value[10] > 100)
    return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
  rnetbridge_bgm_command request = {.epoch = atomic_load(&connection_epoch),
                                    .received_ms = esp_timer_get_time() / 1000,
                                    .operation = op,
                                    .value = payload == 11 ? value[10] : 0,
                                    .x = op == 8 ? (int8_t)value[10] : 0,
                                    .y = op == 8 ? (int8_t)value[11] : 0};
  if (xQueueSend(commands, &request, 0) != pdTRUE) {
    authenticated = false;
    atomic_fetch_add(&connection_epoch, 1);
    ble_gap_terminate(connection, BLE_ERR_REM_USER_CONN_TERM);
    return BLE_ATT_ERR_INSUFFICIENT_RES;
  }
  sequence = seq;
  if (op == 9)
    metadata_refresh = true;
  return 0;
}
static int access_value(uint16_t conn, uint16_t attribute,
                        struct ble_gatt_access_ctxt *ctx, void *arg) {
  (void)conn;
  (void)attribute;
  unsigned index = (unsigned)(uintptr_t)arg;
  if (ctx->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
    uint8_t value[20];
    size_t length = OS_MBUF_PKTLEN(ctx->om);
    if (length > sizeof(value) || os_mbuf_copydata(ctx->om, 0, length, value))
      return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    if (index == 2)
      return command(value, length);
    if (index != 1 || length != 16)
      return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    if (authenticated || failures >= 3 ||
        esp_timer_get_time() / 1000 > auth_deadline)
      return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
    uint8_t expected[32];
    if (!mac("dfreernet.bgmble.v1", NULL, 0, expected))
      return BLE_ATT_ERR_UNLIKELY;
    if (!equal_tag(value, expected, 16))
      return reject_auth();
    if (!mac("dfreernet.bgmble.server.v1", NULL, 0, expected))
      return BLE_ATT_ERR_UNLIKELY;
    memcpy(server_tag, expected, 16);
    authenticated = true;
    metadata_refresh = true;
    return 0;
  }
  if (ctx->op != BLE_GATT_ACCESS_OP_READ_CHR)
    return BLE_ATT_ERR_READ_NOT_PERMITTED;
  if (index == 0)
    return os_mbuf_append(ctx->om, challenge, 16) ? BLE_ATT_ERR_INSUFFICIENT_RES
                                                  : 0;
  if (index == 1)
    return os_mbuf_append(ctx->om, server_tag, 16)
               ? BLE_ATT_ERR_INSUFFICIENT_RES
               : 0;
  if (index >= 3 && !authenticated)
    return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
  uint8_t value[20];
  if (index == 3)
    bgm_status(value);
  else if (index == 4)
    return 0; // Metadata is delivered as ordered notification fragments.
  else {
    portENTER_CRITICAL(&snapshot_lock);
    bool available = index != 5 || have_can;
    memcpy(value, index == 5 ? last_can : snapshot, sizeof(value));
    portEXIT_CRITICAL(&snapshot_lock);
    if (!available)
      return BLE_ATT_ERR_UNLIKELY;
  }
  return os_mbuf_append(ctx->om, value, sizeof(value))
             ? BLE_ATT_ERR_INSUFFICIENT_RES
             : 0;
}
#define SECRET                                                                 \
  (BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_WRITE_ENC |                        \
   BLE_GATT_CHR_F_READ_AUTHEN | BLE_GATT_CHR_F_WRITE_AUTHEN)
static const struct ble_gatt_chr_def characteristics[] = {
    {.uuid = &uuids[0].u,
     .access_cb = access_value,
     .arg = (void *)0,
     .flags = BLE_GATT_CHR_F_READ,
     .val_handle = &handles[0]},
    {.uuid = &uuids[1].u,
     .access_cb = access_value,
     .arg = (void *)1,
     .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | SECRET,
     .val_handle = &handles[1]},
    {.uuid = &uuids[2].u,
     .access_cb = access_value,
     .arg = (void *)2,
     .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP | SECRET,
     .val_handle = &handles[2]},
    {.uuid = &uuids[3].u,
     .access_cb = access_value,
     .arg = (void *)3,
     .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | SECRET,
     .val_handle = &handles[3]},
    {.uuid = &uuids[4].u,
     .access_cb = access_value,
     .arg = (void *)4,
     .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | SECRET,
     .val_handle = &handles[4]},
    {.uuid = &uuids[5].u,
     .access_cb = access_value,
     .arg = (void *)5,
     .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | SECRET,
     .val_handle = &handles[5]},
    {.uuid = &uuids[6].u,
     .access_cb = access_value,
     .arg = (void *)6,
     .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY | SECRET,
     .val_handle = &handles[6]},
    {0}};
static const struct ble_gatt_svc_def services[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY,
     .uuid = &service_uuid.u,
     .characteristics = characteristics},
    {0}};
static void advertise(void);
static int gap_event(struct ble_gap_event *event, void *arg) {
  (void)arg;
  switch (event->type) {
  case BLE_GAP_EVENT_CONNECT:
    if (event->connect.status) {
      advertise();
      break;
    }
    connection = event->connect.conn_handle;
    atomic_fetch_add(&connection_epoch, 1);
    authenticated = false;
    failures = 0;
    sequence = 0;
    metadata_subscribed = false;
    ++generation;
    memset(server_tag, 0, sizeof(server_tag));
    esp_fill_random(challenge, sizeof(challenge));
    auth_deadline = esp_timer_get_time() / 1000 + 60000;
    ESP_LOGI(tag, "BLE connected; waiting for pairing and BGM authentication");
    break;
  case BLE_GAP_EVENT_DISCONNECT:
    connection = BLE_HS_CONN_HANDLE_NONE;
    atomic_fetch_add(&connection_epoch, 1);
    authenticated = false;
    metadata_pending = false;
    metadata_subscribed = false;
    ++generation;
    memset(challenge, 0, sizeof(challenge));
    memset(server_tag, 0, sizeof(server_tag));
    advertise();
    break;
  case BLE_GAP_EVENT_SUBSCRIBE:
    if (event->subscribe.attr_handle == handles[4]) {
      metadata_subscribed = event->subscribe.cur_notify;
      if (metadata_subscribed) {
        metadata_refresh = true;
      }
    }
    break;
  case BLE_GAP_EVENT_REPEAT_PAIRING: {
    struct ble_gap_conn_desc desc;
    if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc))
      return BLE_GAP_REPEAT_PAIRING_IGNORE;
    ble_store_util_delete_peer(&desc.peer_id_addr);
    return BLE_GAP_REPEAT_PAIRING_RETRY;
  }
  case BLE_GAP_EVENT_ADV_COMPLETE:
    advertise();
    break;
  case BLE_GAP_EVENT_PASSKEY_ACTION: {
    struct ble_sm_io io = {0};
    io.action = event->passkey.params.action;
    if (io.action != BLE_SM_IOACT_DISP)
      return BLE_HS_ENOTSUP;
    io.passkey = esp_random() % 1000000;
    ESP_LOGI(tag, "BLE pairing passkey: %06lu", (unsigned long)io.passkey);
    return ble_sm_inject_io(event->passkey.conn_handle, &io);
  }
  default:
    break;
  }
  return 0;
}
static void advertise(void) {
  if (!radio_desired)
    return;
  struct ble_hs_adv_fields fields = {0};
  fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
  fields.uuids128 = (ble_uuid128_t *)&service_uuid;
  fields.num_uuids128 = 1;
  fields.uuids128_is_complete = 1;
  int rc = ble_gap_adv_set_fields(&fields);
  if (rc) {
    ESP_LOGE(tag, "Advertising fields failed: %d", rc);
    return;
  }
  struct ble_hs_adv_fields response = {0};
  response.name = (const uint8_t *)"rnetbridge";
  response.name_len = strlen("rnetbridge");
  response.name_is_complete = 1;
  rc = ble_gap_adv_rsp_set_fields(&response);
  if (rc) {
    ESP_LOGE(tag, "Scan response failed: %d", rc);
    return;
  }
  struct ble_gap_adv_params parameters = {0};
  parameters.conn_mode = BLE_GAP_CONN_MODE_UND;
  parameters.disc_mode = BLE_GAP_DISC_MODE_GEN;
  rc = ble_gap_adv_start(address_type, NULL, BLE_HS_FOREVER, &parameters,
                         gap_event, NULL);
  if (rc)
    ESP_LOGE(tag, "Advertising start failed: %d", rc);
}
static void periodic(struct ble_npl_event *event) {
  (void)event;
  if (!radio_desired)
    return;
  if (authenticated && secured()) {
    if (++tick_count % 5 == 0)
      ble_gatts_chr_updated(handles[3]);
    if (tick_count % 100 == 0)
      ble_gatts_chr_updated(handles[6]);
    portENTER_CRITICAL(&snapshot_lock);
    uint32_t revision = can_revision;
    portEXIT_CRITICAL(&snapshot_lock);
    if (revision != notified_revision) {
      notified_revision = revision;
      ble_gatts_chr_updated(handles[5]);
    }
    portENTER_CRITICAL(&snapshot_lock);
    if (!metadata_pending && metadata_refresh && metadata_subscribed) {
      memcpy(metadata, control_metadata, sizeof(metadata));
      metadata_refresh = false;
      metadata_pending = true;
      metadata_offset = 0;
      ++metadata_message;
    }
    portEXIT_CRITICAL(&snapshot_lock);
    if (metadata_pending && metadata_subscribed) {
      const size_t size = strlen(metadata);
      size_t remaining = size - metadata_offset;
      size_t count = remaining < 16 ? remaining : 16;
      uint8_t fragment[20] = {metadata_message & 255, metadata_message >> 8,
                              metadata_offset / 16, (size + 15) / 16};
      memcpy(fragment + 4, metadata + metadata_offset, count);
      struct os_mbuf *buffer = ble_hs_mbuf_from_flat(fragment, count + 4);
      if (buffer &&
          ble_gatts_notify_custom(connection, handles[4], buffer) == 0) {
        metadata_offset += count;
        metadata_pending = metadata_offset < size;
      }
    }
  }
  ble_npl_callout_reset(&timer, ble_npl_time_ms_to_ticks32(10));
}
static void synchronized(void) {
  int rc = ble_hs_util_ensure_addr(0);
  if (!rc)
    rc = ble_hs_id_infer_auto(0, &address_type);
  if (rc) {
    ESP_LOGE(tag, "BLE address setup failed: %d", rc);
    return;
  }
  advertise();
  ble_npl_callout_reset(&timer, ble_npl_time_ms_to_ticks32(10));
}
static void reset(int reason) {
  connection = BLE_HS_CONN_HANDLE_NONE;
  atomic_fetch_add(&connection_epoch, 1);
  authenticated = false;
  metadata_pending = false;
  metadata_subscribed = false;
  ++generation;
  ESP_LOGW(tag, "BLE host reset: %d", reason);
}
static void host_task(void *arg) {
  (void)arg;
  nimble_port_run();
  nimble_port_freertos_deinit();
}
static esp_err_t start_radio(void) {
  if (!commands)
    commands = xQueueCreate(32, sizeof(rnetbridge_bgm_command));
  if (commands)
    xQueueReset(commands);
  if (!commands)
    return ESP_ERR_NO_MEM;
  nvs_handle_t storage;
  esp_err_t rc = nvs_open("rnetbridge_ble", NVS_READWRITE, &storage);
  if (rc != ESP_OK)
    return rc;
  const char *configured = CONFIG_RNETBRIDGE_BLE_KEY;
  size_t size = sizeof(key);
  if (*configured) {
    if (strlen(configured) != 32) {
      nvs_close(storage);
      return ESP_ERR_INVALID_ARG;
    }
    uint8_t provisioned[16];
    for (size_t i = 0; i < sizeof(provisioned); ++i) {
      unsigned value = 0;
      for (size_t j = 0; j < 2; ++j) {
        char c = configured[2 * i + j];
        unsigned digit;
        if (c >= '0' && c <= '9')
          digit = c - '0';
        else if (c >= 'a' && c <= 'f')
          digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
          digit = c - 'A' + 10;
        else {
          nvs_close(storage);
          return ESP_ERR_INVALID_ARG;
        }
        value = value * 16 + digit;
      }
      provisioned[i] = value;
    }
    rc = nvs_get_blob(storage, "key", key, &size);
    if (rc != ESP_OK || size != sizeof(key) ||
        !equal_tag(key, provisioned, sizeof(key))) {
      memcpy(key, provisioned, sizeof(key));
      rc = nvs_set_blob(storage, "key", key, sizeof(key));
      if (rc == ESP_OK)
        rc = nvs_commit(storage);
    }
    size = sizeof(key);
    ESP_LOGI(tag, "Using configured BGM BLE key");
  } else {
    rc = nvs_get_blob(storage, "key", key, &size);
    if (rc == ESP_ERR_NVS_NOT_FOUND) {
      size = sizeof(key);
      esp_fill_random(key, sizeof(key));
      rc = nvs_set_blob(storage, "key", key, sizeof(key));
      if (rc == ESP_OK)
        rc = nvs_commit(storage);
      if (rc == ESP_OK) {
        char hex[33];
        for (unsigned i = 0; i < 16; ++i)
          snprintf(hex + i * 2, 3, "%02x", key[i]);
        ESP_LOGI(tag, "BGM BLE key (save for app provisioning): %s", hex);
      }
    }
  }
  nvs_close(storage);
  if (rc != ESP_OK)
    return rc;
  if (size != sizeof(key))
    return ESP_ERR_INVALID_SIZE;
  if (mac_key) {
    psa_destroy_key(mac_key);
    mac_key = 0;
  }
  if (psa_crypto_init() != PSA_SUCCESS)
    return ESP_FAIL;
  psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
  psa_set_key_bits(&attributes, 128);
  psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE);
  psa_set_key_algorithm(&attributes, PSA_ALG_HMAC(PSA_ALG_SHA_256));
  psa_status_t crypto_result =
      psa_import_key(&attributes, key, sizeof(key), &mac_key);
  psa_reset_key_attributes(&attributes);
  if (crypto_result != PSA_SUCCESS)
    return ESP_FAIL;
  rnetbridge_ble_update(-1, 0, 0);
  rc = nimble_port_init();
  if (rc != ESP_OK)
    return rc;
  ble_hs_cfg.sync_cb = synchronized;
  ble_hs_cfg.reset_cb = reset;
  ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_ONLY;
  ble_hs_cfg.sm_bonding = 1;
  ble_hs_cfg.sm_mitm = 1;
  ble_hs_cfg.sm_sc = 1;
  ble_hs_cfg.sm_our_key_dist =
      BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  ble_hs_cfg.sm_their_key_dist =
      BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
  ble_svc_gap_init();
  ble_svc_gatt_init();
  int result = ble_svc_gap_device_name_set("rnetbridge");
  if (!result)
    result = ble_gatts_count_cfg(services);
  if (!result)
    result = ble_gatts_add_svcs(services);
  if (result) {
    nimble_port_deinit();
    return ESP_FAIL;
  }
  ble_store_config_init();
  ble_npl_callout_init(&timer, nimble_port_get_dflt_eventq(), periodic, NULL);
  nimble_port_freertos_init(host_task);
  return ESP_OK;
}

void rnetbridge_ble_set_enabled(bool enabled) { radio_desired = enabled; }
bool rnetbridge_ble_radio_active(void) { return radio_active; }
static void radio_manager(void *unused) {
  (void)unused;
  for (;;) {
    if (radio_desired && !radio_active) {
      radio_active = true;
      ESP_ERROR_CHECK(start_radio());
      ESP_LOGI(tag, "BLE radio enabled");
    } else if (!radio_desired && radio_active) {
      authenticated = false;
      atomic_fetch_add(&connection_epoch, 1);
      ble_npl_callout_stop(&timer);
      ESP_ERROR_CHECK(nimble_port_stop() == 0 ? ESP_OK : ESP_FAIL);
      ble_npl_callout_deinit(&timer);
      ESP_ERROR_CHECK(nimble_port_deinit());
      connection = BLE_HS_CONN_HANDLE_NONE;
      metadata_pending = metadata_subscribed = false;
      if (commands)
        xQueueReset(commands);
      if (mac_key) {
        psa_destroy_key(mac_key);
        mac_key = 0;
      }
      radio_active = false;
      ESP_LOGI(tag, "BLE radio paused for CAN registration");
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
esp_err_t rnetbridge_ble_manager_init(void) {
  return xTaskCreate(radio_manager, "ble_radio", 8192, NULL, 4, NULL) == pdPASS
             ? ESP_OK
             : ESP_ERR_NO_MEM;
}
