#pragma once
#include <cstdio>
#define ESP_LOGI(tag, ...)                                                     \
  do {                                                                         \
    std::fprintf(stderr, __VA_ARGS__);                                         \
    std::fputc('\n', stderr);                                                  \
  } while (0)
#define ESP_LOGW(tag, ...) ESP_LOGI(tag, __VA_ARGS__)
