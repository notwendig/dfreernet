/**
 * @file RNetStream.cpp
 * @brief Rnet stream operations.
 */
#include "RNetStream.h"

namespace dongle_recovered::rnet_stream_detail {
void HexByte(std::ostream &os, std::uint8_t v) {
    os << std::hex << std::uppercase << std::setfill('0') << std::setw(2)
       << static_cast<unsigned>(v);
}
} // namespace dongle_recovered::rnet_stream_detail

namespace dongle_recovered::rnet_stream_detail {
void HexData(std::ostream &os, const CCANMsg &m) {
    for (std::uint32_t i = 0; i < m.GetDLC() && i < CCANMsg::DATA_LENGTH; ++i) {
        if (i)
            os << ' ';
        HexByte(os, m[static_cast<int>(i)]);
    }
}
} // namespace dongle_recovered::rnet_stream_detail

namespace dongle_recovered::rnet_stream_detail {
void Node(std::ostream &os, std::uint8_t n) {
    if (n == 0xff)
        os << '?';
    else
        os << static_cast<unsigned>(n);
}
} // namespace dongle_recovered::rnet_stream_detail

namespace dongle_recovered {
std::ostream &operator<<(std::ostream &os, const CRawMsg &m) {
    rnet_stream_detail::StreamState s(os);
    os << "CRawMsg{type="
       << (m.IsUSBMsg()   ? "USB"
           : m.IsCANMsg() ? "CAN"
                          : "UNKNOWN")
       << ", bytes=" << m.GetNumberBytes() << ", raw=";
    for (int i = 0; i < m.GetNumberBytes(); ++i) {
        if (i)
            os << ' ';
        rnet_stream_detail::HexByte(os, m[i]);
    }
    return os << '}';
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::ostream &operator<<(std::ostream &os, const CUSBMsg &m) {
    rnet_stream_detail::StreamState s(os);
    os << "CUSBMsg{cmd=0x";
    rnet_stream_detail::HexByte(os, m.GetCommand());
    os << ", sub=0x";
    rnet_stream_detail::HexByte(os, m.GetSubCommand());
    os << ", data=";
    for (std::size_t i = 0; i < CUSBMsg::DATA_LENGTH; ++i) {
        if (i)
            os << ' ';
        rnet_stream_detail::HexByte(os, m[static_cast<int>(i)]);
    }
    return os << '}';
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::ostream &operator<<(std::ostream &os, const CCANMsg &m) {
    rnet_stream_detail::StreamState s(os);
    os << "CCANMsg{id=0x" << std::hex << std::uppercase << std::setfill('0')
       << std::setw(m.IsExtended() ? 8 : 3) << m.GetID() << ", " << (m.IsExtended() ? "EXT" : "STD")
       << ", " << (m.IsRemote() ? "RTR" : "DATA") << ", dlc=" << std::dec << m.GetDLC()
       << ", data=";
    rnet_stream_detail::HexData(os, m);
    return os << '}';
}
} // namespace dongle_recovered

namespace dongle_recovered {
std::ostream &operator<<(std::ostream &os, const CPOPMsg &m) {
    rnet_stream_detail::StreamState s(os);
    os << "CPOPMsg{id=0x" << std::hex << std::uppercase << std::setfill('0')
       << std::setw(m.IsExtended() ? 8 : 3) << m.GetID() << ", " << (m.IsExtended() ? "EXT" : "STD")
       << ", " << (m.IsRemote() ? "RTR" : "DATA") << ", dlc=" << std::dec << m.GetDLC()
       << ", tc=" << static_cast<unsigned>(m.GetTransferCode())
       << ", role=" << (m.IsServerMsg() ? "server" : "client") << ", client=";
    rnet_stream_detail::Node(os, m.GetClientFromMsg());
    os << ", server=";
    rnet_stream_detail::Node(os, m.GetServerFromMsg());
    if (m.IsPOPSegMsg()) {
        os << ", segment=" << m.GetSegmentNumber() << ", last=" << (m.IsLastSegment() ? 1 : 0);
    } else {
        os << ", odi=0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(6)
           << m.GetODI() << ", size=" << std::dec << m.GetSize() << ", block=" << m.GetBlock()
           << ", quick=" << (m.GetQuickFlag() ? 1 : 0) << ", crcFlag=" << (m.GetCRCFlag() ? 1 : 0);
        if (m.IsAbortMsg())
            os << ", abort=0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(8)
               << m.GetAbortCode();
    }
    os << ", data=";
    rnet_stream_detail::HexData(os, m);
    return os << '}';
}
} // namespace dongle_recovered
