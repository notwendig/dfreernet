/**
 * @file CRawMsg.h
 * @brief Raw dongle message buffer with bounded frame conversion.
 */
#pragma once

namespace dongle_recovered {
class CRawMsg;
class CCANMsg;
class CPOPMsg;
class CUSBMsg;
class CCANMsgResetTimer;
} // namespace dongle_recovered

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dongle_recovered {
class CUSBMsg;

class CCANMsg;

/**
 * @brief Raw dongle message buffer with bounded frame conversion.
 */
class CRawMsg {
  public:
    /**
     * @brief Raw msg len retained by this instance.
     */
    static constexpr std::size_t RAW_MSG_LEN = 19;
    /**
     * @brief Raw msg len v2 retained by this instance.
     */
    static constexpr std::size_t RAW_MSG_LEN_V2 = 13;
    /**
     * @brief Usb typ retained by this instance.
     */
    static constexpr std::uint8_t USB_TYP = 0;
    /**
     * @brief Can typ retained by this instance.
     */
    static constexpr std::uint8_t CAN_TYP = 1;
    /**
     * @brief Max can ident retained by this instance.
     */
    static constexpr std::uint32_t MAX_CAN_IDENT = 0x1fffffffU;
    /**
     * @brief Max dlc retained by this instance.
     */
    static constexpr std::uint32_t MAX_DLC = 8;
    /**
     * @brief Can dlc mask retained by this instance.
     */
    static constexpr std::uint8_t CAN_DLC_MASK = 0x0f;
    /**
     * @brief Can ext index retained by this instance.
     */
    static constexpr int CAN_EXT_INDEX = 2;
    /**
     * @brief Can ext mask retained by this instance.
     */
    static constexpr std::uint8_t CAN_EXT_MASK = 0x08;
    /**
     * @brief Can ext rem index retained by this instance.
     */
    static constexpr int CAN_EXT_REM_INDEX = 4;
    /**
     * @brief Can ext rem mask retained by this instance.
     */
    static constexpr std::uint8_t CAN_EXT_REM_MASK = 0x01;
    /**
     * @brief Can std rem index retained by this instance.
     */
    static constexpr int CAN_STD_REM_INDEX = 2;
    /**
     * @brief Can std rem mask retained by this instance.
     */
    static constexpr std::uint8_t CAN_STD_REM_MASK = 0x10;
    /**
     * @brief Can filter mask retained by this instance.
     */
    static constexpr std::uint8_t CAN_FILTER_MASK = 0xf0;
    /**
     * @brief Msg type index retained by this instance.
     */
    static constexpr int MSG_TYPE_INDEX = 0;

    /**
     * @brief Constructs raw dongle message buffer with bounded frame conversion.
     */
    CRawMsg();
    /**
     * @brief Constructs raw dongle message buffer with bounded frame conversion.
     * @param msg Msg supplied by the caller.
     */
    explicit CRawMsg(const CUSBMsg &msg);
    /**
     * @brief Constructs raw dongle message buffer with bounded frame conversion.
     * @param msg Msg supplied by the caller.
     */
    explicit CRawMsg(const CCANMsg &msg);

    /**
     * @brief Clears data.
     */
    void ClearData();
    /**
     * @brief Adds byte.
     * @param value Value to read, display or apply.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool AddByte(std::uint8_t value);
    /**
     * @brief Implements operator[] for this value or view.
     * @param index Item or byte position.
     * @return The operator[] result.
     */
    std::uint8_t operator[](int index) const;
    /**
     * @brief Implements operator[] for this value or view.
     * @param index Item or byte position.
     * @return The operator[] result.
     */
    std::uint8_t &operator[](int index);
    /**
     * @brief Returns get msg pointer for this craw msg.
     * @return The get msg pointer result.
     */
    const std::uint8_t *GetMsgPointer() const;
    /**
     * @brief Returns get data buffer pointer for this craw msg.
     * @return The get data buffer pointer result.
     */
    const std::uint8_t *GetDataBufferPointer() const;
    /**
     * @brief Returns is complete for this craw msg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsComplete() const;
    /**
     * @brief Returns is canmsg for this craw msg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsCANMsg() const;
    /**
     * @brief Returns is usbmsg for this craw msg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsUSBMsg() const;
    /**
     * @brief Returns get message length for this craw msg.
     * @return The get message length result.
     */
    int GetMessageLength() const;
    /**
     * @brief Returns get number bytes for this craw msg.
     * @return The get number bytes result.
     */
    int GetNumberBytes() const;
    /**
     * @brief Returns calc checksum for this craw msg.
     * @param count Number of bytes, elements or records.
     * @return The calc checksum result.
     */
    std::uint8_t CalcChecksum(int count) const;
    /**
     * @brief Returns is version2 msg for this craw msg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsVersion2Msg() const;

    /**
     * @brief Extracts from.
     * @param msg Msg supplied by the caller.
     */
    void ExtractFrom(const CUSBMsg &msg);
    /**
     * @brief Extracts from.
     * @param msg Msg supplied by the caller.
     */
    void ExtractFrom(const CCANMsg &msg);

  private:
    /**
     * @brief Raw retained by this instance.
     */
    std::array<std::uint8_t, RAW_MSG_LEN> raw_{};
    /**
     * @brief Number bytes retained by this instance.
     */
    std::uint32_t numberBytes_{};
};
} // namespace dongle_recovered
