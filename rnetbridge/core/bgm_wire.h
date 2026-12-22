#pragma once
#include <stdint.h>
#include <stdbool.h>
// Commands are authenticated before entering this queue. Epoch and timestamp
// remain attached until the single CAN task consumes them.
typedef struct {
    uint32_t epoch;
    int64_t received_ms;
    uint8_t operation, value;
    int8_t x,y;
} rnetbridge_bgm_command;
