#pragma once
#include "../core/bgm_wire.h"
#include "esp_err.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
esp_err_t rnetbridge_ble_manager_init(void);
void rnetbridge_ble_set_enabled(bool enabled);
bool rnetbridge_ble_radio_active(void);
void rnetbridge_ble_update(int can_state, uint32_t received, uint32_t dropped);
void rnetbridge_ble_control_update(const uint8_t state[8], uint32_t revision,
                                   const char *metadata);
bool rnetbridge_ble_session(uint32_t *epoch);
bool rnetbridge_ble_command(rnetbridge_bgm_command *command);
void rnetbridge_ble_can(uint32_t identifier, const uint8_t *data,
                        uint8_t length);
#ifdef __cplusplus
}
#endif
