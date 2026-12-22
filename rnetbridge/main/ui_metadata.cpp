#include "ui_metadata.hpp"
#include <algorithm>
#include <cstdio>
namespace rnetbridge {
namespace {
const cJSON *get(const cJSON *v, const char *name) {
  return cJSON_GetObjectItemCaseSensitive(v, name);
}
int integer(const cJSON *v, int fallback = 0) {
  return cJSON_IsNumber(v) ? v->valueint : fallback;
}
const char *string(const cJSON *v, const char *fallback = "") {
  return cJSON_IsString(v) ? v->valuestring : fallback;
}
const cJSON *indexed(const cJSON *v, int index) {
  char key[12];
  snprintf(key, sizeof(key), "%d", index);
  return get(v, key);
}
void copy(cJSON *out, const char *name, const cJSON *value) {
  if (value)
    cJSON_AddItemToObject(out, name, cJSON_Duplicate(value, true));
}
} // namespace
BgmConfig UiMetadata::config() const {
  BgmConfig result;
  const bool ics = std::string(string(get(labels_, "seating_family"))) == "ics";
  const auto softkeys = get(labels_, "softkeys"),
             enabled = get(labels_, "axis_enabled");
  const auto source = get(labels_, ics ? "ics_icon_order" : "axis_displays");
  for (int i = 0; i < 16; ++i)
    result.axes[i] = integer(indexed(source, i + 32)) > 0 &&
                     (!enabled || cJSON_IsTrue(indexed(enabled, i + 32)));
  result.speed_step =
      std::clamp(integer(get(softkeys, "speed_step"), 20), 1, 100);
  for (int mode = 0; mode < 2; ++mode) {
    const auto bindings = indexed(get(softkeys, "modes"), mode),
               disabled = get(softkeys, "disabled");
    for (int i = 0; i < std::min(4, cJSON_GetArraySize(bindings)); ++i) {
      if (cJSON_IsTrue(cJSON_GetArrayItem(disabled, i)))
        continue;
      const auto binding = cJSON_GetArrayItem(bindings, i);
      for (const auto key : {"short", "long"}) {
        int code = integer(get(binding, key), 255);
        if ((code >= 11 && code <= 14) || code == 21 || code == 22 ||
            (code >= 59 && code <= 62))
          result.functions[mode].insert(code);
      }
    }
  }
  return result;
}
std::string UiMetadata::json(const Bgm &bgm, int64_t now,
                             const char *registration_status) const {
  auto root = cJSON_CreateObject();
  cJSON_AddBoolToObject(root, "remote_functions", true);
  cJSON_AddStringToObject(root, "backend", "rnetbridge");
  cJSON_AddStringToObject(root, "configuration_source",
                          labels_ && cJSON_GetArraySize(labels_)
                              ? "enrollment-matched cached configuration"
                              : "unavailable");
  cJSON_AddStringToObject(root, "profile",
                          string(indexed(get(labels_, "profiles"), 7), "BGM"));
  cJSON_AddStringToObject(root, "mode",
                          string(indexed(get(labels_, "modes"), bgm.mode()),
                                 bgm.mode() ? "Seating" : "Drive"));
  const auto &seat = bgm.seat();
  const auto axis = seatAxisCode(seat.axis());
  cJSON_AddStringToObject(root, "axis",
                          string(indexed(get(labels_, "axes"), axis)));
  cJSON_AddStringToObject(root, "seating_family",
                          string(get(labels_, "seating_family"), "other"));
  auto enabled = cJSON_AddObjectToObject(root, "axis_enabled");
  const auto cfg = config();
  for (int i = 0; i < 16; ++i) {
    char key[12];
    snprintf(key, sizeof(key), "%d", i + 32);
    cJSON_AddBoolToObject(enabled, key, cfg.axes[i]);
  }
  copy(root, "axis_displays", get(labels_, "axis_displays"));
  cJSON_AddNumberToObject(root, "axis_picture", seat.pictureMask());
  cJSON_AddNumberToObject(root, "axis_picture_code", axis);
  cJSON_AddNumberToObject(root, "axis_picture_revision", seat.revision() & 255);
  cJSON_AddBoolToObject(root, "legrest_down_visible",
                        seat.legrestDownVisible());
  auto soft = cJSON_AddObjectToObject(root, "softkeys");
  const auto original = get(labels_, "softkeys");
  for (const auto field : {"hold_ms", "speed_step", "disabled"})
    copy(soft, field, get(original, field));
  auto modes = cJSON_AddObjectToObject(soft, "modes");
  char mode[2] = {char('0' + bgm.mode()), 0};
  copy(modes, mode, indexed(get(original, "modes"), bgm.mode()));
  auto functions = cJSON_AddObjectToObject(soft, "function_names");
  for (int function : cfg.functions[bgm.mode()]) {
    char key[12];
    snprintf(key, sizeof(key), "%d", function);
    copy(functions, key, indexed(get(original, "function_names"), function));
  }
  auto telemetry = cJSON_AddObjectToObject(root, "telemetry");
  cJSON_AddNumberToObject(telemetry, "battery_percent", bgm.battery(now));
  const auto warning = get(labels_, "battery_warning");
  cJSON_AddNumberToObject(telemetry, "battery_flash_bars",
                          integer(get(warning, "flash_bars")));
  cJSON_AddBoolToObject(telemetry, "battery_alarm",
                        cJSON_IsTrue(get(warning, "audible_alarm")));
  double speed = bgm.speedKmh(now);
  if (speed >= 0)
    cJSON_AddNumberToObject(telemetry, "speed_kmh", speed);
  else
    cJSON_AddNullToObject(telemetry, "speed_kmh");
  cJSON_AddBoolToObject(telemetry, "speed_restricted", bgm.restricted(now));
  cJSON_AddBoolToObject(telemetry, "distance_valid", bgm.distanceValid(now));
  cJSON_AddNumberToObject(telemetry, "trip_metres", bgm.trip());
  cJSON_AddNumberToObject(telemetry, "total_metres", bgm.total());
  cJSON_AddStringToObject(root, "status",
                          bgm.available(now) ? "rnetbridge ready"
                                             : "Waiting for R-net");
  cJSON_AddStringToObject(root, "detail",
                          !bgm.available(now) && registration_status
                              ? registration_status
                              : bgm.detail());
  char *text = cJSON_PrintUnformatted(root);
  std::string result = text ? text : "{}";
  cJSON_free(text);
  cJSON_Delete(root);
  return result;
}
} // namespace rnetbridge
