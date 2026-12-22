/**
 * @file CCANMsg.h
 * @brief Classic can message representation used by the dongle abi adapter.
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
 * @brief Classic CAN message representation used by the dongle ABI adapter.
 */
class CCANMsg {
  public:
    /** @brief Supported states or choices for filter type. */
    enum FILTER_TYPE : std::uint32_t {
        /** @brief Filter type 0 state or value. */ FILTER_TYPE_0 = 0,
        /** @brief Filter type 1 state or value. */ FILTER_TYPE_1 = 1,
        /** @brief Filter type 2 state or value. */ FILTER_TYPE_2 = 2,
        /** @brief Filter type 3 state or value. */ FILTER_TYPE_3 = 3,
        /** @brief Filter type 4 state or value. */ FILTER_TYPE_4 = 4,
    };

    /**
     * @brief Data length retained by this instance.
     */
    static constexpr std::size_t DATA_LENGTH = 8;
    /**
     * @brief Invalid id retained by this instance.
     */
    static constexpr std::uint32_t INVALID_ID = 0xffffffffU;
    /**
     * @brief Id match mask retained by this instance.
     */
    static constexpr std::uint32_t ID_MATCH_MASK = 0x00000ff0U;
    /**
     * @brief Mode change id retained by this instance.
     */
    static constexpr std::uint32_t MODE_CHANGE_ID = 0x60U;
    /**
     * @brief Profile change id retained by this instance.
     */
    static constexpr std::uint32_t PROFILE_CHANGE_ID = 0x50U;
    /**
     * @brief Node mask retained by this instance.
     */
    static constexpr std::uint32_t NODE_MASK = 0xf00U;
    /**
     * @brief Pop id retained by this instance.
     */
    static constexpr std::uint32_t POP_ID = 0x780U;
    /**
     * @brief Pop mask retained by this instance.
     */
    static constexpr std::uint32_t POP_MASK = 0x7e0U;
    /**
     * @brief Slot changed std id retained by this instance.
     */
    static constexpr std::uint32_t SLOT_CHANGED_STD_ID = 0x540U;

    /**
     * @brief Constructs classic can message representation used by the dongle abi adapter.
     */
    CCANMsg();
    /**
     * @brief Constructs classic can message representation used by the dongle abi adapter.
     * @param raw Raw supplied by the caller.
     */
    explicit CCANMsg(const CRawMsg &raw);
    /**
     * @brief Releases the resources owned by this ccanmsg instance.
     */
    virtual ~CCANMsg();

    /**
     * @brief Clears msg.
     */
    void ClearMsg();
    /**
     * @brief Converts ccanmsg.
     * @param raw Raw supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool Convert(const CRawMsg &raw);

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
     * @brief Returns get service id for this ccanmsg.
     * @return The get service id result.
     */
    std::uint32_t GetServiceID() const;
    /**
     * @brief Performs set id for ccanmsg.
     * @param id Protocol, parameter or resource identifier.
     */
    void SetID(std::uint32_t id);
    /**
     * @brief Returns get id for this ccanmsg.
     * @return The get id result.
     */
    std::uint32_t GetID() const;
    /**
     * @brief Returns get standard id for this ccanmsg.
     * @return The get standard id result.
     */
    std::uint32_t GetStandardID() const;

    /**
     * @brief Performs set extended for ccanmsg.
     * @param extended Extended supplied by the caller.
     */
    void SetExtended(bool extended);
    /**
     * @brief Returns is extended for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsExtended() const;
    /**
     * @brief Returns is standard for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsStandard() const;

    /**
     * @brief Performs set remote for ccanmsg.
     * @param remote Remote supplied by the caller.
     */
    void SetRemote(bool remote);
    /**
     * @brief Returns is remote for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsRemote() const;
    /**
     * @brief Returns is data for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsData() const;

    /**
     * @brief Returns get dlc for this ccanmsg.
     * @return The get dlc result.
     */
    std::uint32_t GetDLC() const;
    /**
     * @brief Performs set dlc for ccanmsg.
     * @param dlc Dlc supplied by the caller.
     */
    void SetDLC(std::uint32_t dlc);

    /**
     * @brief Performs set filter type for ccanmsg.
     * @param type Type supplied by the caller.
     */
    void SetFilterType(FILTER_TYPE type);
    /**
     * @brief Returns get filter type for this ccanmsg.
     * @return The get filter type result.
     */
    FILTER_TYPE GetFilterType() const;
    /**
     * @brief Returns is unfiltered msg for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsUnfilteredMsg() const;

    /**
     * @brief Returns is popmsg for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsPOPMsg() const;
    /**
     * @brief Returns std idmatches for this ccanmsg.
     * @param value Value to read, display or apply.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool StdIDMatches(std::uint32_t value) const;
    /**
     * @brief Returns get node from service message for this ccanmsg.
     * @return The get node from service message result.
     */
    std::uint8_t GetNodeFromServiceMessage() const;
    /**
     * @brief Performs insert node into service message for ccanmsg.
     * @param node Controller node identifier.
     */
    void InsertNodeIntoServiceMessage(std::uint8_t node);
    /**
     * @brief Returns is mode change msg for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsModeChangeMsg() const;
    /**
     * @brief Returns is profile change msg for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsProfileChangeMsg() const;
    /**
     * @brief Returns is slot changed msg for this ccanmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsSlotChangedMsg() const;

    /**
     * @brief Returns get data for this ccanmsg.
     * @param value Value to read, display or apply.
     */
    void GetData(std::uint8_t &value) const;
    /**
     * @brief Returns get data for this ccanmsg.
     * @param value Value to read, display or apply.
     */
    void GetData(std::uint16_t &value) const;
    /**
     * @brief Returns get data for this ccanmsg.
     * @param value Value to read, display or apply.
     */
    void GetData(std::uint32_t &value) const;

    /**
     * @brief Performs set server node for ccanmsg.
     * @param node Controller node identifier.
     */
    static void SetServerNode(std::uint8_t node);
    /**
     * @brief Performs set client node for ccanmsg.
     * @param node Controller node identifier.
     */
    static void SetClientNode(std::uint8_t node);
    /**
     * @brief Performs set client server nodes for ccanmsg.
     * @param client Client supplied by the caller.
     * @param server Server supplied by the caller.
     */
    static void SetClientServerNodes(std::uint8_t client, std::uint8_t server);
    /**
     * @brief Returns the get client node value.
     * @return The get client node result.
     */
    static std::uint8_t GetClientNode();
    /**
     * @brief Returns the get server node value.
     * @return The get server node result.
     */
    static std::uint8_t GetServerNode();

  protected:
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id_{INVALID_ID};
    /**
     * @brief Data retained by this instance.
     */
    std::array<std::uint8_t, DATA_LENGTH> data_{};
    /**
     * @brief Extended retained by this instance.
     */
    bool extended_{};
    /**
     * @brief Remote retained by this instance.
     */
    bool remote_{};
    /**
     * @brief Dlc retained by this instance.
     */
    std::uint32_t dlc_{};
    /**
     * @brief Filter type retained by this instance.
     */
    FILTER_TYPE filterType_{FILTER_TYPE_4};

    /**
     * @brief Client retained by this instance.
     */
    static std::uint8_t client_;
    /**
     * @brief Server retained by this instance.
     */
    static std::uint8_t server_;
};
} // namespace dongle_recovered
