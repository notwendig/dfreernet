/**
 * @file CPOPMsg.cpp
 * @brief Pop protocol fields layered on a classic can message.
 */
#include "CPOPMsg.h"
#include "internal/DongleMessages/functions.h"

namespace dongle_recovered {
CPOPMsg::CPOPMsg() : CCANMsg() {
    ClearMsg();
}
} // namespace dongle_recovered

namespace dongle_recovered {
CPOPMsg::CPOPMsg(const CCANMsg &msg) : CCANMsg(msg) {}
} // namespace dongle_recovered

namespace dongle_recovered {
CPOPMsg::CPOPMsg(POP_MSG_TYPE type) : CCANMsg() {
    SetType(type);
}
} // namespace dongle_recovered

namespace dongle_recovered {
CPOPMsg::CPOPMsg(POP_MSG_TYPE type, std::uint32_t odi, std::uint32_t size, std::uint32_t block)
    : CCANMsg() {
    SetType(type);
    SetODI(odi);
    SetSize(size);
    SetBlock(block);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetODI(std::uint32_t value) {
    data_[1] = static_cast<std::uint8_t>(value);
    data_[2] = static_cast<std::uint8_t>(value >> 8);
    data_[3] = static_cast<std::uint8_t>(value >> 16);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetODI() const {
    return static_cast<std::uint32_t>(data_[1]) | (static_cast<std::uint32_t>(data_[2]) << 8) |
           (static_cast<std::uint32_t>(data_[3]) << 16);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetSize(std::uint32_t value) {
    data_[4] = static_cast<std::uint8_t>(value);
    data_[5] = static_cast<std::uint8_t>(value >> 8);
    data_[6] = static_cast<std::uint8_t>(value >> 16);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetSize() const {
    return static_cast<std::uint32_t>(data_[4]) | (static_cast<std::uint32_t>(data_[5]) << 8) |
           (static_cast<std::uint32_t>(data_[6]) << 16);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetBlock(std::uint32_t value) {
    data_[7] = static_cast<std::uint8_t>(value);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetBlock() const {
    return data_[7];
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsPOPSegMsg() const {
    return IsPOPMsg() && IsExtended();
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsSegMsg() const {
    return IsExtended();
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsServerMsg() const {
    return ((GetStandardID() >> 4) & 1U) != 0;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsClientMsg() const {
    return !IsServerMsg();
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CPOPMsg::GetTransferCode() const {
    if (!IsPOPMsg())
        return TC_ILLEGAL;
    return IsExtended() ? static_cast<std::uint8_t>((id_ >> POP_SEG_TC_SHIFT) & 0x03U)
                        : static_cast<std::uint8_t>(data_[0] >> POP_QCK_TC_SHIFT);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::SetTransferCode(std::uint8_t value) {
    if (value > 3)
        return false;
    if (IsExtended())
        id_ = (id_ & ~POP_SEG_TC_MASK) | (static_cast<std::uint32_t>(value) << POP_SEG_TC_SHIFT);
    else
        data_[0] =
            static_cast<std::uint8_t>((data_[0] & POP_QCK_TC_MASK) | (value << POP_QCK_TC_SHIFT));
    return true;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsLastSegment() const {
    return IsPOPMsg() && IsExtended() && GetTransferCode() == 3;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::IsAbortMsg() const {
    return !IsExtended() && IsPOPMsg() && GetTransferCode() == TC_ABORT;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetQuickFlag(bool enabled) {
    if (enabled)
        data_[0] |= QUICK_BIT;
    else
        data_[0] &= static_cast<std::uint8_t>(~QUICK_BIT);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::GetQuickFlag() const {
    return (data_[0] & QUICK_BIT) == QUICK_BIT;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetCRCFlag(bool enabled) {
    if (enabled)
        data_[0] |= CRC_BIT;
    else
        data_[0] &= static_cast<std::uint8_t>(~CRC_BIT);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CPOPMsg::GetCRCFlag() const {
    return (data_[0] & CRC_BIT) == CRC_BIT;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetCRC(std::uint16_t crc) {
    data_[4] = static_cast<std::uint8_t>(crc);
    data_[5] = static_cast<std::uint8_t>(crc >> 8);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetAbortCode() const {
    return static_cast<std::uint32_t>(data_[4]) | (static_cast<std::uint32_t>(data_[5]) << 8) |
           (static_cast<std::uint32_t>(data_[6]) << 16) |
           (static_cast<std::uint32_t>(data_[7]) << 24);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetSegmentNumber() const {
    return id_ & SEGMENT_MASK;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetSegmentNumber(std::uint32_t segment) {
    id_ = (id_ & 0xffff0000U) | (segment & SEGMENT_MASK);
}
} // namespace dongle_recovered

namespace dongle_recovered {
const std::uint8_t *CPOPMsg::GetDataBuffer() const {
    return data_.data();
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CPOPMsg::GetDataPOPSeg(std::uint8_t *out) const {
    for (std::uint32_t i = 0; i < dlc_; ++i)
        out[i] = data_[i];
    return dlc_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
CPOPMsg &CPOPMsg::GetDataFrom(const CCANMsg &msg) {
    static_cast<CCANMsg &>(*this) = msg;
    return *this;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CPOPMsg::GetNodeFromID() const {
    return static_cast<std::uint8_t>(GetStandardID() & 0x0fU);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetNodeToID(std::uint8_t node) {
    if (!IsExtended())
        id_ ^= (id_ ^ static_cast<std::uint32_t>(node)) & 0x0fU;
    else
        id_ ^= (id_ ^ (static_cast<std::uint32_t>(node) << POP_SEG_NODE_SHIFT)) & POP_SEG_NODE_MASK;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CPOPMsg::GetNodeFromData() const {
    if (IsPOPMsg() && !IsExtended())
        return data_[0] & CODE_DATA_NODE_MASK;
    return 0xff;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetNodeToData(std::uint8_t node) {
    if (!IsExtended() && node < 16)
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0xf0) | node);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetClientServerToMsg(std::uint8_t client, std::uint8_t server) {
    if (!IsPOPMsg())
        return;
    if (IsClientMsg()) {
        SetNodeToID(client);
        if (!IsExtended())
            SetNodeToData(server);
    } else {
        SetNodeToID(server);
        if (!IsExtended())
            SetNodeToData(client);
    }
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetClientToMsg(std::uint8_t client) {
    if (!IsPOPMsg() || client >= 16)
        return;
    if (IsClientMsg())
        SetNodeToID(client);
    else if (!IsExtended())
        SetNodeToData(client);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetServerToMsg(std::uint8_t server) {
    if (!IsPOPMsg())
        return;
    if (IsServerMsg())
        SetNodeToID(server);
    else if (!IsExtended() && server < 16)
        SetNodeToData(server);
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CPOPMsg::GetClientFromMsg() const {
    if (!IsPOPMsg())
        return 0xff;
    if (IsClientMsg())
        return GetNodeFromID();
    if (!IsExtended())
        return GetNodeFromData();
    return 0xff;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CPOPMsg::GetServerFromMsg() const {
    if (!IsPOPMsg())
        return 0xff;
    if (IsServerMsg())
        return GetNodeFromID();
    if (!IsExtended())
        return GetNodeFromData();
    return 0xff;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CPOPMsg::SetType(POP_MSG_TYPE type) {
    ClearMsg();
    switch (static_cast<std::uint32_t>(type)) {
    case 2:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0xc0);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 3:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x20);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 5:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x40);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 7:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x10);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 9:
        extended_ = true;
        id_ = 0x1e000000U;
        break;
    case 10:
        extended_ = true;
        id_ = 0x1e010000U;
        break;
    case 12:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x80);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 14:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x50);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    case 17:
        extended_ = true;
        id_ = 0x1e030000U;
        dlc_ = 0;
        break;
    case 20:
        data_[0] = static_cast<std::uint8_t>((data_[0] & 0x0f) | 0x80);
        extended_ = false;
        id_ = 0x780;
        dlc_ = 8;
        break;
    default:
        break;
    }
    SetClientServerToMsg(GetClientNode(), GetServerNode());
}
} // namespace dongle_recovered
