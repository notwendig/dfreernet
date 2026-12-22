/**
 * @file CRawMsg.cpp
 * @brief Raw dongle message buffer with bounded frame conversion.
 */
#include "CRawMsg.h"
#include "internal/DongleMessages/functions.h"

namespace dongle_recovered {
CRawMsg::CRawMsg() {
    ClearData();
}
} // namespace dongle_recovered

namespace dongle_recovered {
CRawMsg::CRawMsg(const CUSBMsg &msg) {
    ClearData();
    ExtractFrom(msg);
}
} // namespace dongle_recovered

namespace dongle_recovered {
CRawMsg::CRawMsg(const CCANMsg &msg) {
    ClearData();
    ExtractFrom(msg);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CRawMsg::ClearData() {
    raw_.fill(0);
    numberBytes_ = 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CRawMsg::AddByte(std::uint8_t value) {
    if (numberBytes_ == RAW_MSG_LEN)
        return false;
    raw_[numberBytes_++] = value;
    return true;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CRawMsg::operator[](int index) const {
    return raw_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t &CRawMsg::operator[](int index) {
    return raw_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
const std::uint8_t *CRawMsg::GetMsgPointer() const {
    return raw_.data();
}
} // namespace dongle_recovered

namespace dongle_recovered {
const std::uint8_t *CRawMsg::GetDataBufferPointer() const {
    return raw_.data() + 3;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CRawMsg::IsComplete() const {
    return numberBytes_ == RAW_MSG_LEN;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CRawMsg::IsCANMsg() const {
    return raw_[0] == CAN_TYP;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CRawMsg::IsUSBMsg() const {
    return raw_[0] == USB_TYP;
}
} // namespace dongle_recovered

namespace dongle_recovered {
int CRawMsg::GetMessageLength() const {
    return static_cast<int>(RAW_MSG_LEN);
}
} // namespace dongle_recovered

namespace dongle_recovered {
int CRawMsg::GetNumberBytes() const {
    return static_cast<int>(numberBytes_);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CRawMsg::CalcChecksum(int count) const {
    std::uint8_t checksum = 0;
    for (int i = 0; i < count; ++i)
        checksum ^= raw_[static_cast<std::size_t>(i)];
    return checksum;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CRawMsg::IsVersion2Msg() const {
    return numberBytes_ == (RAW_MSG_LEN_V2 + 1) &&
           CalcChecksum(static_cast<int>(RAW_MSG_LEN_V2)) == raw_[RAW_MSG_LEN_V2];
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CRawMsg::ExtractFrom(const CUSBMsg &msg) {
    raw_[0] = USB_TYP;
    raw_[1] = msg.GetCommand();
    raw_[2] = msg.GetSubCommand();
    for (std::size_t i = 0; i < CUSBMsg::DATA_LENGTH; ++i)
        raw_[3 + i] = msg[static_cast<int>(i)];
    // Original machine code deliberately does not change numberBytes_ here.
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CRawMsg::ExtractFrom(const CCANMsg &msg) {
    raw_.fill(0);
    raw_[0] = CAN_TYP;

    std::uint32_t packed = 0;
    if (msg.IsExtended()) {
        std::uint32_t high = (msg.GetID() & 0xffff0000U) | 0x00030000U;
        high <<= 1;
        const std::uint32_t low = msg.GetID() & 0x0003ffffU;
        high <<= 1;
        high |= low;
        packed = high << 1;
        if (msg.IsRemote())
            packed |= 0x00000001U;
    } else {
        packed = msg.GetID() << 21;
        if (msg.IsRemote())
            packed |= 0x00100000U;
    }

    raw_[1] = static_cast<std::uint8_t>(packed >> 24);
    raw_[2] = static_cast<std::uint8_t>(packed >> 16);
    raw_[3] = static_cast<std::uint8_t>(packed >> 8);
    raw_[4] = static_cast<std::uint8_t>(packed);

    const std::uint32_t dlc = std::min<std::uint32_t>(msg.GetDLC(), 8U);
    for (std::uint32_t i = 0; i < dlc; ++i)
        raw_[5 + i] = msg[static_cast<int>(i)];
    raw_[13] = static_cast<std::uint8_t>(dlc);
    // Original machine code deliberately does not change numberBytes_ here.
}
} // namespace dongle_recovered
