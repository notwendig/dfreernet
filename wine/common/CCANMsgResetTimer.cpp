/**
 * @file CCANMsgResetTimer.cpp
 * @brief Can message requesting the dongle timer reset.
 */
#include "CCANMsgResetTimer.h"
#include "internal/DongleMessages/functions.h"

namespace dongle_recovered {
CCANMsgResetTimer::CCANMsgResetTimer() : CCANMsg() {
    id_ = 0x1c240f01U;
    extended_ = true;
    remote_ = false;
    dlc_ = 0;
}
} // namespace dongle_recovered
