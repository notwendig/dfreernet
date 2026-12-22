/**
 * @file CUSBMsg.cpp
 * @brief Usb dongle command and its bounded data payload.
 */
#include "CUSBMsg.h"
#include "internal/DongleMessages/functions.h"

namespace dongle_recovered {
CUSBMsg::~CUSBMsg() = default;
CUSBMsg &CUSBMsg::operator=(const CUSBMsg &) = default;
} // namespace dongle_recovered

namespace dongle_recovered {
CUSBMsg::CUSBMsg() {
    ClearData();
}
} // namespace dongle_recovered

namespace dongle_recovered {
CUSBMsg::CUSBMsg(const CRawMsg &raw) {
    ClearData();
    GetFromRaw(raw);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::ClearData() {
    command_ = 0;
    subCommand_ = 0;
    data_.fill(0);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::GetFromRaw(const CRawMsg &raw) {
    command_ = raw[1];
    subCommand_ = raw[2];
    for (std::size_t i = 0; i < DATA_LENGTH; ++i)
        data_[i] = raw[static_cast<int>(3 + i)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CUSBMsg::operator[](int index) const {
    return data_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t &CUSBMsg::operator[](int index) {
    return data_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CUSBMsg::GetCommand() const {
    return command_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCommand(std::uint8_t value) {
    command_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CUSBMsg::GetSubCommand() const {
    return subCommand_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetSubCommand(std::uint8_t value) {
    subCommand_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CUSBMsg::GetByteData(int index) const {
    return data_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint16_t CUSBMsg::GetWordData(int index) const {
    const auto i = static_cast<std::size_t>(index);
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(data_[i]) << 8) | data_[i + 1]);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CUSBMsg::GetDWordData(int index) const {
    const auto i = static_cast<std::size_t>(index);
    return (static_cast<std::uint32_t>(data_[i]) << 24) |
           (static_cast<std::uint32_t>(data_[i + 1]) << 16) |
           (static_cast<std::uint32_t>(data_[i + 2]) << 8) |
           static_cast<std::uint32_t>(data_[i + 3]);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint64_t CUSBMsg::GetQWordData(int index) const {
    std::uint64_t value = 0;
    const auto i = static_cast<std::size_t>(index);
    for (std::size_t n = 0; n < 8; ++n)
        value = (value << 8) | data_[i + n];
    return value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
const std::uint8_t *CUSBMsg::GetDataPointer() const {
    return data_.data();
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CUSBMsg::MatchesCommand(std::uint8_t c, std::uint8_t s) const {
    return command_ == c && subCommand_ == s;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CUSBMsg::IsStatus_0() const {
    return MatchesCommand(CMD_STATUS, SUB_STATUS_0);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CUSBMsg::IsSystemConnected() const {
    return data_[1] == ATTACHED || data_[1] == ATTACHING;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CUSBMsg::IsSystemAttached() const {
    return data_[1] == ATTACHED;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteXYCount(std::uint8_t value) {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_XY_CNT_W;
    data_[0] = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteFilterRegisters(std::uint8_t a0, std::uint8_t a1, std::uint8_t a2,
                                         std::uint8_t a3, std::uint8_t a4, std::uint8_t a5,
                                         std::uint8_t a6, std::uint8_t a7, std::uint8_t a8) {
    command_ = USBCMD_FILTER;
    subCommand_ = FLT_FLT_W;
    data_[0] = a0;
    data_[1] = a1;
    data_[2] = a2;
    data_[3] = a3;
    data_[4] = a4;
    data_[5] = a5;
    data_[6] = a6;
    data_[7] = a7;
    data_[8] = a8;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteFilterMode(std::uint8_t value) {
    command_ = USBCMD_FILTER;
    subCommand_ = FLT_MODE_W;
    data_[0] = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteConduit(bool enabled) {
    command_ = USBCMD_CONDUIT;
    subCommand_ = CONDUIT_W;
    data_[0] = enabled ? 1 : 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteAwake(bool enabled) {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_CANSLP_W;
    data_[0] = enabled ? 1 : 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdReadEEPROM(std::uint8_t address) {
    command_ = USBCMD_E2;
    subCommand_ = E2_ACCESS_R;
    data_[0] = address;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteUSBTickleTime(std::uint16_t value) {
    command_ = USBCMD_MODES;
    subCommand_ = MDE_AUTOTX_W;
    data_[0] = static_cast<std::uint8_t>(value >> 8);
    data_[1] = static_cast<std::uint8_t>(value);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteSleepDisable(bool enabled) {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_SLP_DISABLE_W;
    data_[0] = enabled ? 1 : 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWritePassThrough(bool enabled) {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_PASSTHRU_W;
    data_[0] = enabled ? 1 : 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteFlashOverCAN(bool enabled) {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_FLASH_W;
    data_[0] = enabled ? 1 : 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteLEDTimeout(std::uint16_t first, std::uint16_t second) {
    command_ = USBCMD_LED;
    subCommand_ = LED_TIMEOUT_W;
    EncodeLedTimeout(data_, 0, first);
    EncodeLedTimeout(data_, 3, second);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdWriteEEPROM(std::uint8_t address, std::uint16_t value) {
    command_ = USBCMD_E2;
    subCommand_ = E2_ACCESS_W;
    data_[0] = address;
    data_[1] = static_cast<std::uint8_t>(value >> 8);
    data_[2] = static_cast<std::uint8_t>(value);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CUSBMsg::SetCmdReadService() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_PARAM_R;
}

void CUSBMsg::SetCmdClearService() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_PARAM_W;
}

void CUSBMsg::SetCmdReadXYCount() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_XY_CNT_R;
}

void CUSBMsg::SetCmdReadKeys() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_KEYS_R;
}

void CUSBMsg::SetCmdReadLiveFaultOrganID() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_FAULT_R;
}

void CUSBMsg::SetCmdWriteLiveFaultOrganIDClear() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_FAULT_W;
}

void CUSBMsg::SetCmdReadErrors() {
    command_ = USBCMD_MODES;
    subCommand_ = MDE_ERRS_R;
}

void CUSBMsg::SetCmdClearErrors() {
    command_ = USBCMD_MODES;
    subCommand_ = MDE_ERRS_W;
}

void CUSBMsg::SetCmdReadUSBTickleTime() {
    command_ = USBCMD_MODES;
    subCommand_ = MDE_AUTOTX_R;
}

void CUSBMsg::SetCmdPing() {
    command_ = USBCMD_MODES;
    subCommand_ = MDE_PING;
}

void CUSBMsg::SetCmdReadLEDTimeout() {
    command_ = USBCMD_LED;
    subCommand_ = LED_TIMEOUT_R;
}

void CUSBMsg::SetCmdReadFW() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_FWVER_R;
}

void CUSBMsg::SetCmdReadStatus() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_STATUS_R;
}

void CUSBMsg::SetCmdReadSleepDisable() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_SLP_DISABLE_R;
}

void CUSBMsg::SetCmdReadRealTimeClock() {
    command_ = USBCMD_SERVICE;
    subCommand_ = SVC_RTC_R;
}

void CUSBMsg::SetCmdReadPassThrough() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_PASSTHRU_R;
}

void CUSBMsg::SetCmdReadFlashOverCAN() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_FLASH_R;
}

void CUSBMsg::SetCmdReadFilterRegisters() {
    command_ = USBCMD_FILTER;
    subCommand_ = FLT_FLT_R;
}

void CUSBMsg::SetCmdReadFilterMode() {
    command_ = USBCMD_FILTER;
    subCommand_ = FLT_MODE_R;
}

void CUSBMsg::SetCmdCPUReset() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_RESET_W;
}

void CUSBMsg::SetCmdCANReadSleep() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_CANSLP_R;
}

void CUSBMsg::SetCmdCANWriteSleep() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_CANSLP_W;
}

void CUSBMsg::SetCmdReadAwake() {
    command_ = USBCMD_CPU;
    subCommand_ = CPU_CANSLP_R;
}

void CUSBMsg::SetCmdReadConduit() {
    command_ = USBCMD_CONDUIT;
    subCommand_ = CONDUIT_R;
}
} // namespace dongle_recovered
