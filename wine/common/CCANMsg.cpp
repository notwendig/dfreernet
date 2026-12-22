/**
 * @file CCANMsg.cpp
 * @brief Classic can message representation used by the dongle abi adapter.
 */
#include "CCANMsg.h"
#include "internal/DongleMessages/functions.h"

namespace dongle_recovered {
CCANMsg::~CCANMsg() = default;

CCANMsg::CCANMsg() {
    ClearMsg();
}
} // namespace dongle_recovered

namespace dongle_recovered {
CCANMsg::CCANMsg(const CRawMsg &raw) {
    ClearMsg();
    Convert(raw);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::ClearMsg() {
    id_ = INVALID_ID;
    data_.fill(0);
    extended_ = false;
    remote_ = false;
    dlc_ = 0;
    filterType_ = FILTER_TYPE_4;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CCANMsg::operator[](int index) const {
    return data_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t &CCANMsg::operator[](int index) {
    return data_[static_cast<std::size_t>(index)];
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CCANMsg::GetServiceID() const {
    return id_ & 0xfffff0ffU;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetID(std::uint32_t id) {
    id_ = id;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CCANMsg::GetID() const {
    return id_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CCANMsg::GetStandardID() const {
    return extended_ ? (id_ >> 18) : id_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetExtended(bool value) {
    extended_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsExtended() const {
    return extended_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsStandard() const {
    return !extended_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetRemote(bool value) {
    remote_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsRemote() const {
    return remote_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsData() const {
    return !remote_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint32_t CCANMsg::GetDLC() const {
    return dlc_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetDLC(std::uint32_t value) {
    dlc_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetFilterType(FILTER_TYPE value) {
    filterType_ = value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
CCANMsg::FILTER_TYPE CCANMsg::GetFilterType() const {
    return filterType_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsUnfilteredMsg() const {
    return filterType_ == FILTER_TYPE_1 || filterType_ == FILTER_TYPE_3;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsPOPMsg() const {
    std::uint32_t value = id_;
    if (extended_)
        value >>= 18;
    return (value & POP_MASK) == POP_ID;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::StdIDMatches(std::uint32_t value) const {
    std::uint32_t id = id_;
    if (extended_)
        id >>= 18;
    return (id & ID_MATCH_MASK) == value;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CCANMsg::GetNodeFromServiceMessage() const {
    return static_cast<std::uint8_t>((id_ >> 8) & 0x0fU);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::InsertNodeIntoServiceMessage(std::uint8_t node) {
    id_ = (id_ & 0xfffff0ffU) | (static_cast<std::uint32_t>(node) << 8);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsModeChangeMsg() const {
    return !extended_ && ((id_ & ID_MATCH_MASK) == MODE_CHANGE_ID) && data_[0] != 0x90;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsProfileChangeMsg() const {
    return !extended_ && ((id_ & ID_MATCH_MASK) == PROFILE_CHANGE_ID);
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::IsSlotChangedMsg() const {
    return GetStandardID() == SLOT_CHANGED_STD_ID;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::GetData(std::uint8_t &value) const {
    value = data_[0];
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::GetData(std::uint16_t &value) const {
    value = static_cast<std::uint16_t>(data_[0]) | (static_cast<std::uint16_t>(data_[1]) << 8);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::GetData(std::uint32_t &value) const {
    value = static_cast<std::uint32_t>(data_[0]) | (static_cast<std::uint32_t>(data_[1]) << 8) |
            (static_cast<std::uint32_t>(data_[2]) << 16) |
            (static_cast<std::uint32_t>(data_[3]) << 24);
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetServerNode(std::uint8_t node) {
    server_ = node;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetClientNode(std::uint8_t node) {
    client_ = node;
}
} // namespace dongle_recovered

namespace dongle_recovered {
void CCANMsg::SetClientServerNodes(std::uint8_t client, std::uint8_t server) {
    client_ = client;
    server_ = server;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CCANMsg::GetClientNode() {
    return client_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::uint8_t CCANMsg::GetServerNode() {
    return server_;
}
} // namespace dongle_recovered

namespace dongle_recovered {
bool CCANMsg::Convert(const CRawMsg &raw) {
    if (!raw.IsCANMsg() || (raw[13] & CRawMsg::CAN_DLC_MASK) > CRawMsg::MAX_DLC)
        return false;

    data_.fill(0);
    id_ = INVALID_ID;
    extended_ = (raw[CRawMsg::CAN_EXT_INDEX] & CRawMsg::CAN_EXT_MASK) == CRawMsg::CAN_EXT_MASK;
    remote_ = false;
    dlc_ = 0;
    filterType_ = FILTER_TYPE_4;

    if (extended_) {
        remote_ = (raw[CRawMsg::CAN_EXT_REM_INDEX] & CRawMsg::CAN_EXT_REM_MASK) ==
                  CRawMsg::CAN_EXT_REM_MASK;
        std::uint32_t encoded = (static_cast<std::uint32_t>(raw[1]) << 24) |
                                (static_cast<std::uint32_t>(raw[2]) << 16) |
                                (static_cast<std::uint32_t>(raw[3]) << 8) |
                                static_cast<std::uint32_t>(raw[4]);
        const std::uint32_t upper = (encoded >> 2) & 0x3ff80000U;
        const std::uint32_t lower = encoded & 0x0007fffeU;
        id_ = (upper | lower) >> 1;
    } else {
        remote_ = (raw[CRawMsg::CAN_STD_REM_INDEX] & CRawMsg::CAN_STD_REM_MASK) ==
                  CRawMsg::CAN_STD_REM_MASK;
        id_ = (static_cast<std::uint32_t>(raw[1]) << 3) | (static_cast<std::uint32_t>(raw[2]) >> 5);
    }

    dlc_ = raw[13] & CRawMsg::CAN_DLC_MASK;
    for (std::uint32_t i = 0; i < dlc_; ++i)
        data_[i] = raw[5 + static_cast<int>(i)];

    if (raw[1] == 0x01)
        filterType_ = FILTER_TYPE_0;
    else if (raw[1] == 0x10)
        filterType_ = FILTER_TYPE_1;
    else
        filterType_ = ((raw[1] & 0xfc) == 0xf0) ? FILTER_TYPE_2 : FILTER_TYPE_3;
    return true;
}
} // namespace dongle_recovered
