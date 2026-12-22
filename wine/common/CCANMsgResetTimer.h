/**
 * @file CCANMsgResetTimer.h
 * @brief Can message requesting the dongle timer reset.
 */
#pragma once
#include "CCANMsg.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dongle_recovered {
class CUSBMsg;

class CCANMsg;

/**
 * @brief CAN message requesting the dongle timer reset.
 */
class CCANMsgResetTimer : public CCANMsg {
  public:
    /**
     * @brief Constructs can message requesting the dongle timer reset.
     */
    CCANMsgResetTimer();
};
} // namespace dongle_recovered
