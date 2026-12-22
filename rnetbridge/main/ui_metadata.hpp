#pragma once
#include "../core/bgm.hpp"
#include "cJSON.h"
#include <string>
namespace rnetbridge {
class UiMetadata {
public:
  explicit UiMetadata(const char *json) : labels_(cJSON_Parse(json)) {}
  ~UiMetadata() { cJSON_Delete(labels_); }
  UiMetadata(const UiMetadata &) = delete;
  UiMetadata &operator=(const UiMetadata &) = delete;
  BgmConfig config() const;
  std::string json(const Bgm &, int64_t now,
                   const char *registration_status = nullptr) const;

private:
  cJSON *labels_;
};
} // namespace rnetbridge
