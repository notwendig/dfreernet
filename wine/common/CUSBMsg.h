/**
 * @file CUSBMsg.h
 * @brief Usb dongle command and its bounded data payload.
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
 * @brief USB dongle command and its bounded data payload.
 */
class CUSBMsg {
  public:
    /**
     * @brief Data length retained by this instance.
     */
    static constexpr std::size_t DATA_LENGTH = 16;

    /**
     * @brief Not attached retained by this instance.
     */
    static constexpr std::uint8_t NOT_ATTACHED = 0;
    /**
     * @brief Attaching retained by this instance.
     */
    static constexpr std::uint8_t ATTACHING = 1;
    /**
     * @brief Attached retained by this instance.
     */
    static constexpr std::uint8_t ATTACHED = 2;
    /**
     * @brief Cmd status retained by this instance.
     */
    static constexpr std::uint8_t CMD_STATUS = 0xff;
    /**
     * @brief Sub status 0 retained by this instance.
     */
    static constexpr std::uint8_t SUB_STATUS_0 = 0;

    /**
     * @brief Usbcmd service retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_SERVICE = 1;
    /**
     * @brief Usbcmd modes retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_MODES = 2;
    /**
     * @brief Usbcmd led retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_LED = 3;
    /**
     * @brief Usbcmd filter retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_FILTER = 4;
    /**
     * @brief Usbcmd cpu retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_CPU = 5;
    /**
     * @brief Usbcmd pop retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_POP = 6;
    /**
     * @brief Usbcmd e2 retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_E2 = 7;
    /**
     * @brief Usbcmd conduit retained by this instance.
     */
    static constexpr std::uint8_t USBCMD_CONDUIT = 8;

    /**
     * @brief Svc param r retained by this instance.
     */
    static constexpr std::uint8_t SVC_PARAM_R = 0;
    /**
     * @brief Svc param w retained by this instance.
     */
    static constexpr std::uint8_t SVC_PARAM_W = 1;
    /**
     * @brief Svc xy cnt r retained by this instance.
     */
    static constexpr std::uint8_t SVC_XY_CNT_R = 2;
    /**
     * @brief Svc xy cnt w retained by this instance.
     */
    static constexpr std::uint8_t SVC_XY_CNT_W = 3;
    /**
     * @brief Svc keys r retained by this instance.
     */
    static constexpr std::uint8_t SVC_KEYS_R = 4;
    /**
     * @brief Svc fault r retained by this instance.
     */
    static constexpr std::uint8_t SVC_FAULT_R = 5;
    /**
     * @brief Svc fault w retained by this instance.
     */
    static constexpr std::uint8_t SVC_FAULT_W = 6;
    /**
     * @brief Svc rtc r retained by this instance.
     */
    static constexpr std::uint8_t SVC_RTC_R = 7;

    /**
     * @brief Mde errs r retained by this instance.
     */
    static constexpr std::uint8_t MDE_ERRS_R = 0;
    /**
     * @brief Mde errs w retained by this instance.
     */
    static constexpr std::uint8_t MDE_ERRS_W = 1;
    /**
     * @brief Mde autotx r retained by this instance.
     */
    static constexpr std::uint8_t MDE_AUTOTX_R = 2;
    /**
     * @brief Mde autotx w retained by this instance.
     */
    static constexpr std::uint8_t MDE_AUTOTX_W = 3;
    /**
     * @brief Mde ping retained by this instance.
     */
    static constexpr std::uint8_t MDE_PING = 4;

    /**
     * @brief Led timeout r retained by this instance.
     */
    static constexpr std::uint8_t LED_TIMEOUT_R = 0;
    /**
     * @brief Led timeout w retained by this instance.
     */
    static constexpr std::uint8_t LED_TIMEOUT_W = 1;

    /**
     * @brief Flt flt r retained by this instance.
     */
    static constexpr std::uint8_t FLT_FLT_R = 0;
    /**
     * @brief Flt flt w retained by this instance.
     */
    static constexpr std::uint8_t FLT_FLT_W = 1;
    /**
     * @brief Flt mode r retained by this instance.
     */
    static constexpr std::uint8_t FLT_MODE_R = 2;
    /**
     * @brief Flt mode w retained by this instance.
     */
    static constexpr std::uint8_t FLT_MODE_W = 3;

    /**
     * @brief Cpu reset w retained by this instance.
     */
    static constexpr std::uint8_t CPU_RESET_W = 0;
    /**
     * @brief Cpu canslp r retained by this instance.
     */
    static constexpr std::uint8_t CPU_CANSLP_R = 1;
    /**
     * @brief Cpu canslp w retained by this instance.
     */
    static constexpr std::uint8_t CPU_CANSLP_W = 2;
    /**
     * @brief Cpu fwver r retained by this instance.
     */
    static constexpr std::uint8_t CPU_FWVER_R = 3;
    /**
     * @brief Cpu status r retained by this instance.
     */
    static constexpr std::uint8_t CPU_STATUS_R = 4;
    /**
     * @brief Cpu slp disable w retained by this instance.
     */
    static constexpr std::uint8_t CPU_SLP_DISABLE_W = 5;
    /**
     * @brief Cpu slp disable r retained by this instance.
     */
    static constexpr std::uint8_t CPU_SLP_DISABLE_R = 6;
    /**
     * @brief Cpu passthru w retained by this instance.
     */
    static constexpr std::uint8_t CPU_PASSTHRU_W = 7;
    /**
     * @brief Cpu passthru r retained by this instance.
     */
    static constexpr std::uint8_t CPU_PASSTHRU_R = 8;
    /**
     * @brief Cpu flash r retained by this instance.
     */
    static constexpr std::uint8_t CPU_FLASH_R = 9;
    /**
     * @brief Cpu flash w retained by this instance.
     */
    static constexpr std::uint8_t CPU_FLASH_W = 10;

    /**
     * @brief Pop client r retained by this instance.
     */
    static constexpr std::uint8_t POP_CLIENT_R = 0;
    /**
     * @brief Pop client w retained by this instance.
     */
    static constexpr std::uint8_t POP_CLIENT_W = 1;
    /**
     * @brief Pop server r retained by this instance.
     */
    static constexpr std::uint8_t POP_SERVER_R = 2;
    /**
     * @brief Pop server w retained by this instance.
     */
    static constexpr std::uint8_t POP_SERVER_W = 3;

    /**
     * @brief E2 access r retained by this instance.
     */
    static constexpr std::uint8_t E2_ACCESS_R = 0;
    /**
     * @brief E2 access w retained by this instance.
     */
    static constexpr std::uint8_t E2_ACCESS_W = 1;
    /**
     * @brief Conduit r retained by this instance.
     */
    static constexpr std::uint8_t CONDUIT_R = 0;
    /**
     * @brief Conduit w retained by this instance.
     */
    static constexpr std::uint8_t CONDUIT_W = 1;

    /**
     * @brief Constructs usb dongle command and its bounded data payload.
     */
    CUSBMsg();
    /**
     * @brief Constructs usb dongle command and its bounded data payload.
     * @param raw Raw supplied by the caller.
     */
    explicit CUSBMsg(const CRawMsg &raw);
    /**
     * @brief Releases the resources owned by this cusbmsg instance.
     */
    virtual ~CUSBMsg();

    /**
     * @brief Clears data.
     */
    void ClearData();
    /**
     * @brief Performs get from raw for cusbmsg.
     * @param raw Raw supplied by the caller.
     */
    void GetFromRaw(const CRawMsg &raw);
    /**
     * @brief Implements operator= for this value or view.
     * @param argument1 Argument1 supplied by the caller.
     * @return The operator= result.
     */
    CUSBMsg &operator=(const CUSBMsg &argument1);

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
     * @brief Returns get command for this cusbmsg.
     * @return The get command result.
     */
    std::uint8_t GetCommand() const;
    /**
     * @brief Performs set command for cusbmsg.
     * @param value Value to read, display or apply.
     */
    void SetCommand(std::uint8_t value);
    /**
     * @brief Returns get sub command for this cusbmsg.
     * @return The get sub command result.
     */
    std::uint8_t GetSubCommand() const;
    /**
     * @brief Performs set sub command for cusbmsg.
     * @param value Value to read, display or apply.
     */
    void SetSubCommand(std::uint8_t value);
    /**
     * @brief Returns get byte data for this cusbmsg.
     * @param index Item or byte position.
     * @return The get byte data result.
     */
    std::uint8_t GetByteData(int index) const;
    /**
     * @brief Returns get word data for this cusbmsg.
     * @param index Item or byte position.
     * @return The get word data result.
     */
    std::uint16_t GetWordData(int index) const;
    /**
     * @brief Returns get dword data for this cusbmsg.
     * @param index Item or byte position.
     * @return The get dword data result.
     */
    std::uint32_t GetDWordData(int index) const;
    /**
     * @brief Returns get qword data for this cusbmsg.
     * @param index Item or byte position.
     * @return The get qword data result.
     */
    std::uint64_t GetQWordData(int index) const;
    /**
     * @brief Returns get data pointer for this cusbmsg.
     * @return The get data pointer result.
     */
    const std::uint8_t *GetDataPointer() const;

    /**
     * @brief Returns the get data length value.
     * @return The get data length result.
     * @note Defined in the header because constant evaluation requires the definition.
     */
    static constexpr std::uint32_t GetDataLength() {
        return DATA_LENGTH;
    }

    template <typename T> /**
                           * @brief Performs set data for cusbmsg.
                           * @param index Item or byte position.
                           * @param value Value to read, display or apply.
                           */
    void SetData(int index, T value) = delete;
    template <typename T> /**
                           * @brief Performs get data for cusbmsg.
                           * @param index Item or byte position.
                           * @param value Value to read, display or apply.
                           */
    void GetData(int index, T &value) const = delete;

    /**
     * @brief Returns matches command for this cusbmsg.
     * @param command Command supplied by the caller.
     * @param subCommand Sub command supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool MatchesCommand(std::uint8_t command, std::uint8_t subCommand) const;
    /**
     * @brief Returns is status 0 for this cusbmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsStatus_0() const;
    /**
     * @brief Returns is system connected for this cusbmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsSystemConnected() const;
    /**
     * @brief Returns is system attached for this cusbmsg.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool IsSystemAttached() const;

    /**
     * @brief Performs set cmd read service for cusbmsg.
     */
    void SetCmdReadService();
    /**
     * @brief Performs set cmd clear service for cusbmsg.
     */
    void SetCmdClearService();
    /**
     * @brief Performs set cmd read xycount for cusbmsg.
     */
    void SetCmdReadXYCount();
    /**
     * @brief Performs set cmd write xycount for cusbmsg.
     * @param value Value to read, display or apply.
     */
    void SetCmdWriteXYCount(std::uint8_t value);
    /**
     * @brief Performs set cmd read keys for cusbmsg.
     */
    void SetCmdReadKeys();
    /**
     * @brief Performs set cmd read live fault organ id for cusbmsg.
     */
    void SetCmdReadLiveFaultOrganID();
    /**
     * @brief Performs set cmd write live fault organ idclear for cusbmsg.
     */
    void SetCmdWriteLiveFaultOrganIDClear();
    /**
     * @brief Performs set cmd read errors for cusbmsg.
     */
    void SetCmdReadErrors();
    /**
     * @brief Performs set cmd clear errors for cusbmsg.
     */
    void SetCmdClearErrors();
    /**
     * @brief Performs set cmd read usbtickle time for cusbmsg.
     */
    void SetCmdReadUSBTickleTime();
    /**
     * @brief Performs set cmd ping for cusbmsg.
     */
    void SetCmdPing();
    /**
     * @brief Performs set cmd read ledtimeout for cusbmsg.
     */
    void SetCmdReadLEDTimeout();
    /**
     * @brief Performs set cmd read fw for cusbmsg.
     */
    void SetCmdReadFW();
    /**
     * @brief Performs set cmd read status for cusbmsg.
     */
    void SetCmdReadStatus();
    /**
     * @brief Performs set cmd read sleep disable for cusbmsg.
     */
    void SetCmdReadSleepDisable();
    /**
     * @brief Performs set cmd read real time clock for cusbmsg.
     */
    void SetCmdReadRealTimeClock();
    /**
     * @brief Performs set cmd read pass through for cusbmsg.
     */
    void SetCmdReadPassThrough();
    /**
     * @brief Performs set cmd read flash over can for cusbmsg.
     */
    void SetCmdReadFlashOverCAN();
    /**
     * @brief Performs set cmd read filter registers for cusbmsg.
     */
    void SetCmdReadFilterRegisters();
    /**
     * @brief Performs set cmd write filter registers for cusbmsg.
     * @param a0 A0 supplied by the caller.
     * @param a1 A1 supplied by the caller.
     * @param a2 A2 supplied by the caller.
     * @param a3 A3 supplied by the caller.
     * @param a4 A4 supplied by the caller.
     * @param a5 A5 supplied by the caller.
     * @param a6 A6 supplied by the caller.
     * @param a7 A7 supplied by the caller.
     * @param a8 A8 supplied by the caller.
     */
    void SetCmdWriteFilterRegisters(std::uint8_t a0, std::uint8_t a1, std::uint8_t a2,
                                    std::uint8_t a3, std::uint8_t a4, std::uint8_t a5,
                                    std::uint8_t a6, std::uint8_t a7, std::uint8_t a8);
    /**
     * @brief Performs set cmd read filter mode for cusbmsg.
     */
    void SetCmdReadFilterMode();
    /**
     * @brief Performs set cmd write filter mode for cusbmsg.
     * @param value Value to read, display or apply.
     */
    void SetCmdWriteFilterMode(std::uint8_t value);
    /**
     * @brief Performs set cmd cpureset for cusbmsg.
     */
    void SetCmdCPUReset();
    /**
     * @brief Performs set cmd canread sleep for cusbmsg.
     */
    void SetCmdCANReadSleep();
    /**
     * @brief Performs set cmd canwrite sleep for cusbmsg.
     */
    void SetCmdCANWriteSleep();
    /**
     * @brief Performs set cmd read awake for cusbmsg.
     */
    void SetCmdReadAwake();
    /**
     * @brief Performs set cmd read conduit for cusbmsg.
     */
    void SetCmdReadConduit();
    /**
     * @brief Performs set cmd write conduit for cusbmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCmdWriteConduit(bool enabled);
    /**
     * @brief Performs set cmd write awake for cusbmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCmdWriteAwake(bool enabled);
    /**
     * @brief Performs set cmd read eeprom for cusbmsg.
     * @param address Address supplied by the caller.
     */
    void SetCmdReadEEPROM(std::uint8_t address);
    /**
     * @brief Performs set cmd write usbtickle time for cusbmsg.
     * @param value Value to read, display or apply.
     */
    void SetCmdWriteUSBTickleTime(std::uint16_t value);
    /**
     * @brief Performs set cmd write sleep disable for cusbmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCmdWriteSleepDisable(bool enabled);
    /**
     * @brief Performs set cmd write pass through for cusbmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCmdWritePassThrough(bool enabled);
    /**
     * @brief Performs set cmd write flash over can for cusbmsg.
     * @param enabled Enabled supplied by the caller.
     */
    void SetCmdWriteFlashOverCAN(bool enabled);
    /**
     * @brief Performs set cmd write ledtimeout for cusbmsg.
     * @param first First supplied by the caller.
     * @param second Second supplied by the caller.
     */
    void SetCmdWriteLEDTimeout(std::uint16_t first, std::uint16_t second);
    /**
     * @brief Performs set cmd write eeprom for cusbmsg.
     * @param address Address supplied by the caller.
     * @param value Value to read, display or apply.
     */
    void SetCmdWriteEEPROM(std::uint8_t address, std::uint16_t value);

  private:
    /**
     * @brief Command retained by this instance.
     */
    std::uint8_t command_{};
    /**
     * @brief Sub command retained by this instance.
     */
    std::uint8_t subCommand_{};
    /**
     * @brief Data retained by this instance.
     */
    std::array<std::uint8_t, DATA_LENGTH> data_{};
};
} // namespace dongle_recovered

namespace dongle_recovered {
template <>
/**
 * @brief Performs set data<bool> for cusbmsg.
 * @param index Item or byte position.
 * @param value Value to read, display or apply.
 * @note Header definition is required for template instantiation or specialization.
 */
inline void CUSBMsg::SetData<bool>(int index, bool value) {
    data_[static_cast<std::size_t>(index)] = value ? 1 : 0;
}

template <>
/**
 * @brief Returns get data<bool> for this cusbmsg.
 * @param index Item or byte position.
 * @param value Value to read, display or apply.
 * @note Header definition is required for template instantiation or specialization.
 */
inline void CUSBMsg::GetData<bool>(int index, bool &value) const {
    value = data_[static_cast<std::size_t>(index)] != 0;
}
} // namespace dongle_recovered
