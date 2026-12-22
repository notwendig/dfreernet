/**
 * @file CPOPMsg.h
 * @brief Pop protocol fields layered on a classic can message.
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
 * @brief POP protocol fields layered on a classic CAN message.
 */
class CPOPMsg : public CCANMsg {
  public:
    // The original DLL exported the enum type name but not its member names.
    // Numeric values are therefore preserved verbatim instead of guessed labels.
    /** @brief Supported states or choices for pop msg type. */
    enum POP_MSG_TYPE : std::uint32_t {
        /** @brief Pop type 2 state or value. */ POP_TYPE_2 = 2,
        /** @brief Pop type 3 state or value. */ POP_TYPE_3 = 3,
        /** @brief Pop type 4 state or value. */ POP_TYPE_4 = 4,
        /** @brief Pop type 5 state or value. */ POP_TYPE_5 = 5,
        /** @brief Pop type 6 state or value. */ POP_TYPE_6 = 6,
        /** @brief Pop type 7 state or value. */ POP_TYPE_7 = 7,
        /** @brief Pop type 8 state or value. */ POP_TYPE_8 = 8,
        /** @brief Pop type 9 state or value. */ POP_TYPE_9 = 9,
        /** @brief Pop type 10 state or value. */ POP_TYPE_10 = 10,
        /** @brief Pop type 11 state or value. */ POP_TYPE_11 = 11,
        /** @brief Pop type 12 state or value. */ POP_TYPE_12 = 12,
        /** @brief Pop type 13 state or value. */ POP_TYPE_13 = 13,
        /** @brief Pop type 14 state or value. */ POP_TYPE_14 = 14,
        /** @brief Pop type 15 state or value. */ POP_TYPE_15 = 15,
        /** @brief Pop type 16 state or value. */ POP_TYPE_16 = 16,
        /** @brief Pop type 17 state or value. */ POP_TYPE_17 = 17,
        /** @brief Pop type 18 state or value. */ POP_TYPE_18 = 18,
        /** @brief Pop type 19 state or value. */ POP_TYPE_19 = 19,
        /** @brief Pop type 20 state or value. */ POP_TYPE_20 = 20,
    };

    /**
     * @brief Code data node mask retained by this instance.
     */
    static constexpr std::uint8_t CODE_DATA_NODE_MASK = 0x0f;
    /**
     * @brief Crc bit retained by this instance.
     */
    static constexpr std::uint8_t CRC_BIT = 0x10;
    /**
     * @brief Quick bit retained by this instance.
     */
    static constexpr std::uint8_t QUICK_BIT = 0x20;
    /**
     * @brief Pop code data index retained by this instance.
     */
    static constexpr std::uint32_t POP_CODE_DATA_INDEX = 0;
    /**
     * @brief Pop qck node mask retained by this instance.
     */
    static constexpr std::uint32_t POP_QCK_NODE_MASK = 0x0f;
    /**
     * @brief Pop qck req id retained by this instance.
     */
    static constexpr std::uint32_t POP_QCK_REQ_ID = 0x780;
    /**
     * @brief Pop qck res id retained by this instance.
     */
    static constexpr std::uint32_t POP_QCK_RES_ID = 0x790;
    /**
     * @brief Pop qck tc index retained by this instance.
     */
    static constexpr std::uint32_t POP_QCK_TC_INDEX = 0;
    /**
     * @brief Pop qck tc mask retained by this instance.
     */
    static constexpr std::uint8_t POP_QCK_TC_MASK = 0x3f;
    /**
     * @brief Pop qck tc shift retained by this instance.
     */
    static constexpr std::uint32_t POP_QCK_TC_SHIFT = 6;
    /**
     * @brief Pop seg node mask retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_NODE_MASK = 0x003c0000U;
    /**
     * @brief Pop seg node shift retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_NODE_SHIFT = 18;
    /**
     * @brief Pop seg req id retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_REQ_ID = 0x1e400000U;
    /**
     * @brief Pop seg res id retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_RES_ID = 0x1e000000U;
    /**
     * @brief Pop seg tc mask retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_TC_MASK = 0x00030000U;
    /**
     * @brief Pop seg tc shift retained by this instance.
     */
    static constexpr std::uint32_t POP_SEG_TC_SHIFT = 16;
    /**
     * @brief Segment mask retained by this instance.
     */
    static constexpr std::uint32_t SEGMENT_MASK = 0xffffU;

    /**
     * @brief Tc dls req retained by this instance.
     */
    static constexpr std::uint8_t TC_DLS_REQ = 0;
    /**
     * @brief Tc dls req last retained by this instance.
     */
    static constexpr std::uint8_t TC_DLS_REQ_LAST = 1;
    /**
     * @brief Tc dls res retained by this instance.
     */
    static constexpr std::uint8_t TC_DLS_RES = 1;
    /**
     * @brief Tc dl req retained by this instance.
     */
    static constexpr std::uint8_t TC_DL_REQ = 0;
    /**
     * @brief Tc dl res retained by this instance.
     */
    static constexpr std::uint8_t TC_DL_RES = 1;
    /**
     * @brief Tc end retained by this instance.
     */
    static constexpr std::uint8_t TC_END = 2;
    /**
     * @brief Tc abort retained by this instance.
     */
    static constexpr std::uint8_t TC_ABORT = 3;
    /**
     * @brief Tc illegal retained by this instance.
     */
    static constexpr std::uint8_t TC_ILLEGAL = 0xff;
    /**
     * @brief Tc uls req retained by this instance.
     */
    static constexpr std::uint8_t TC_ULS_REQ = 2;
    /**
     * @brief Tc uls req last retained by this instance.
     */
    static constexpr std::uint8_t TC_ULS_REQ_LAST = 3;
    /**
     * @brief Tc uls res retained by this instance.
     */
    static constexpr std::uint8_t TC_ULS_RES = 3;
    /**
     * @brief Tc ul req retained by this instance.
     */
    static constexpr std::uint8_t TC_UL_REQ = 1;
    /**
     * @brief Tc ul res retained by this instance.
     */
    static constexpr std::uint8_t TC_UL_RES = 0;

    /**
     * @brief Constructs pop protocol fields layered on a classic can message.
     */
    CPOPMsg();
    /**
     * @brief Constructs pop protocol fields layered on a classic can message.
     * @param msg Msg supplied by the caller.
     */
    explicit CPOPMsg(const CCANMsg &msg);
    /**
     * @brief Constructs pop protocol fields layered on a classic can message.
     * @param type Type supplied by the caller.
     */
    explicit CPOPMsg(POP_MSG_TYPE type);
    /**
     * @brief Constructs pop protocol fields layered on a classic can message.
     * @param type Type supplied by the caller.
     * @param odi POP object dictionary index.
     * @param size Size of the input or requested range.
     * @param block Block supplied by the caller.
     */
    CPOPMsg(POP_MSG_TYPE type, std::uint32_t odi, std::uint32_t size, std::uint32_t block);

    /**
     * @brief Performs set odi for cpopmsg.
     * @param value Value to read, display or apply.
     */
    void SetODI(std::uint32_t value);
    /**
     * @brief Returns get odi for this cpopmsg.
     * @return The get odi result.
     */
    std::uint32_t GetODI() const;
    /**
     * @brief Performs set size for cpopmsg.
     * @param value Value to read, display or apply.
     */
    void SetSize(std::uint32_t value);
    /**
     * @brief Returns get size for this cpopmsg.
     * @return The get size result.
     */
    std::uint32_t GetSize() const;
    /**
     * @brief Performs set block for cpopmsg.
     * @param value Value to read, display or apply.
     */
    void SetBlock(std::uint32_t value);
    /**
     * @brief Returns get block for this cpopmsg.
     * @return The get block result.
     */
    std::uint32_t GetBlock() const;

    /**
     * @brief Returns is popseg msg for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsPOPSegMsg() const;
    /**
     * @brief Returns is seg msg for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsSegMsg() const;
    /**
     * @brief Returns is server msg for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsServerMsg() const;
    /**
     * @brief Returns is client msg for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsClientMsg() const;
    /**
     * @brief Returns get transfer code for this cpopmsg.
     * @return The get transfer code result.
     */
    std::uint8_t GetTransferCode() const;
    /**
     * @brief Returns the set transfer code value.
     * @param value Value to read, display or apply.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool SetTransferCode(std::uint8_t value);
    /**
     * @brief Returns is last segment for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsLastSegment() const;
    /**
     * @brief Returns is abort msg for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsAbortMsg() const;

    /**
     * @brief Performs set quick flag for cpopmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetQuickFlag(bool enabled);
    /**
     * @brief Returns get quick flag for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool GetQuickFlag() const;
    /**
     * @brief Performs set crcflag for cpopmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCRCFlag(bool enabled);
    /**
     * @brief Returns get crcflag for this cpopmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool GetCRCFlag() const;

    /**
     * @brief Performs set crc for cpopmsg.
     * @param crc Crc supplied by the caller.
     */
    void SetCRC(std::uint16_t crc);
    /**
     * @brief Returns get abort code for this cpopmsg.
     * @return The get abort code result.
     */
    std::uint32_t GetAbortCode() const;

    /**
     * @brief Returns get segment number for this cpopmsg.
     * @return The get segment number result.
     */
    std::uint32_t GetSegmentNumber() const;
    /**
     * @brief Performs set segment number for cpopmsg.
     * @param segment Segment supplied by the caller.
     */
    void SetSegmentNumber(std::uint32_t segment);
    /**
     * @brief Returns get data buffer for this cpopmsg.
     * @return The get data buffer result.
     */
    const std::uint8_t *GetDataBuffer() const;
    /**
     * @brief Returns get data popseg for this cpopmsg.
     * @param out Out supplied by the caller.
     * @return The get data popseg result.
     */
    std::uint32_t GetDataPOPSeg(std::uint8_t *out) const;
    /**
     * @brief Returns the get data from value.
     * @param msg Msg supplied by the caller.
     * @return The get data from result.
     */
    CPOPMsg &GetDataFrom(const CCANMsg &msg);

    /**
     * @brief Performs set client server to msg for cpopmsg.
     * @param client Client supplied by the caller.
     * @param server Server supplied by the caller.
     */
    void SetClientServerToMsg(std::uint8_t client, std::uint8_t server);
    /**
     * @brief Performs set client to msg for cpopmsg.
     * @param client Client supplied by the caller.
     */
    void SetClientToMsg(std::uint8_t client);
    /**
     * @brief Performs set server to msg for cpopmsg.
     * @param server Server supplied by the caller.
     */
    void SetServerToMsg(std::uint8_t server);
    /**
     * @brief Returns get client from msg for this cpopmsg.
     * @return The get client from msg result.
     */
    std::uint8_t GetClientFromMsg() const;
    /**
     * @brief Returns get server from msg for this cpopmsg.
     * @return The get server from msg result.
     */
    std::uint8_t GetServerFromMsg() const;

    /**
     * @brief Performs set type for cpopmsg.
     * @param type Type supplied by the caller.
     */
    void SetType(POP_MSG_TYPE type);

  private:
    /**
     * @brief Returns get node from id for this cpopmsg.
     * @return The get node from id result.
     */
    std::uint8_t GetNodeFromID() const;
    /**
     * @brief Performs set node to id for cpopmsg.
     * @param node Controller node identifier.
     */
    void SetNodeToID(std::uint8_t node);
    /**
     * @brief Returns get node from data for this cpopmsg.
     * @return The get node from data result.
     */
    std::uint8_t GetNodeFromData() const;
    /**
     * @brief Performs set node to data for cpopmsg.
     * @param node Controller node identifier.
     */
    void SetNodeToData(std::uint8_t node);
};
} // namespace dongle_recovered
