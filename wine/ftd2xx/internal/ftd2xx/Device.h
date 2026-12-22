/**
 * @file Device.h
 * @brief Per-handle dongle state, buffers, protocol progress and operating mode.
 */
#pragma once
#include "BlockReadState.h"
#include "BlockWriteState.h"
#include "PeriodicSource.h"
#include "PostWriteState.h"
#include "ReplayStep.h"
#include "ScheduledFrame.h"
#include "StoredBlock.h"
#include "types.h"
#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace detail_ftd2xx {
/**
 * @brief Per-handle dongle state, buffers, protocol progress and operating mode.
 */
struct Device {
    /**
     * @brief Cs retained by this instance.
     */
    CRITICAL_SECTION cs{};
    /**
     * @brief Log cs retained by this instance.
     */
    CRITICAL_SECTION logCs{};
    /**
     * @brief Opened retained by this instance.
     */
    bool opened = false;
    /**
     * @brief Input stopped retained by this instance.
     */
    bool inputStopped = false;
    /**
     * @brief Event handle retained by this instance.
     */
    HANDLE eventHandle = nullptr;
    /**
     * @brief Event mask retained by this instance.
     */
    DWORD eventMask = 0;
    /**
     * @brief Event status retained by this instance.
     */
    DWORD eventStatus = 0;
    /**
     * @brief Read timeout retained by this instance.
     */
    ULONG readTimeout = 300;
    /**
     * @brief Write timeout retained by this instance.
     */
    ULONG writeTimeout = 300;
    /**
     * @brief Latency retained by this instance.
     */
    UCHAR latency = 16;
    /**
     * @brief Usb in size retained by this instance.
     */
    ULONG usbInSize = 4096;
    /**
     * @brief Usb out size retained by this instance.
     */
    ULONG usbOutSize = 4096;
    /**
     * @brief Baud rate retained by this instance.
     */
    ULONG baudRate = 115200;
    /**
     * @brief Word length retained by this instance.
     */
    UCHAR wordLength = 8;
    /**
     * @brief Stop bits retained by this instance.
     */
    UCHAR stopBits = 0;
    /**
     * @brief Parity retained by this instance.
     */
    UCHAR parity = 0;
    /**
     * @brief Flow control retained by this instance.
     */
    USHORT flowControl = 0;
    /**
     * @brief Dtr retained by this instance.
     */
    bool dtr = false;
    /**
     * @brief Rts retained by this instance.
     */
    bool rts = false;
    /**
     * @brief Break on retained by this instance.
     */
    bool breakOn = false;
    /**
     * @brief Wait mask retained by this instance.
     */
    DWORD waitMask = 0;
    /**
     * @brief Divisor retained by this instance.
     */
    USHORT divisor = 0;
    /**
     * @brief Bit mask retained by this instance.
     */
    UCHAR bitMask = 0;
    /**
     * @brief Bit mode retained by this instance.
     */
    UCHAR bitMode = 0;
    /**
     * @brief Rx retained by this instance.
     */
    std::deque<unsigned char> rx;
    /**
     * @brief Tx stream retained by this instance.
     */
    std::vector<unsigned char> txStream;
    /**
     * @brief User area retained by this instance.
     */
    std::array<unsigned char, kUserAreaSize> userArea{};
    /**
     * @brief Eeprom retained by this instance.
     */
    std::array<unsigned short, 256> eeprom{};
    /**
     * @brief Filter mode retained by this instance.
     */
    unsigned char filterMode = 0;
    /**
     * @brief Flash over can retained by this instance.
     */
    bool flashOverCan = false;
    // Legacy replay/state fields remain in the source only to keep the historical
    // clean-room parser code buildable. RNET-CAN-ONLY-V21 never activates them.
    /**
     * @brief Replay mode retained by this instance.
     */
    bool replayMode = false;
    /**
     * @brief Can backend retained by this instance.
     */
    bool canBackend = false;
    /**
     * @brief Can index retained by this instance.
     */
    int canIndex = -1;
    /**
     * @brief Device name retained by this instance.
     */
    std::string deviceName = "can0";
    /**
     * @brief Can proxy socket retained by this instance.
     */
    SOCKET canProxySocket = INVALID_SOCKET;
    /**
     * @brief Can proxy address retained by this instance.
     */
    sockaddr_in canProxyAddress{};
    /**
     * @brief Can proxy thread retained by this instance.
     */
    HANDLE canProxyThread = nullptr;
    /**
     * @brief Can proxy stop retained by this instance.
     */
    volatile LONG canProxyStop = 0;
    /**
     * @brief Can proxy online retained by this instance.
     */
    bool canProxyOnline = false;
    /**
     * @brief Emulate reenumeration retained by this instance.
     */
    bool emulateReenumeration = false;
    /**
     * @brief Reenumeration pending retained by this instance.
     */
    bool reenumerationPending = false;
    /**
     * @brief Reopen failures remaining retained by this instance.
     */
    unsigned reopenFailuresRemaining = 0;
    /**
     * @brief Ever opened retained by this instance.
     */
    bool everOpened = false;
    /**
     * @brief Replay retained by this instance.
     */
    std::vector<ReplayStep> replay;
    /**
     * @brief Replay pos retained by this instance.
     */
    size_t replayPos = 0;
    /**
     * @brief Replay has timing retained by this instance.
     */
    bool replayHasTiming = false;

    /**
     * @brief Scheduled retained by this instance.
     */
    std::deque<ScheduledFrame> scheduled;
    /**
     * @brief Periodic retained by this instance.
     */
    std::vector<PeriodicSource> periodic;
    /**
     * @brief Status periodic retained by this instance.
     */
    PeriodicSource statusPeriodic{};

    // RNET-CAN-LIVE-V16
    // Device=canN derives chair presence strictly from recent external SocketCAN RX.
    // No CAN RX -> no synthetic attached/filter-status RX.
    /**
     * @brief Can last rx us retained by this instance.
     */
    std::uint64_t canLastRxUs = 0;
    /**
     * @brief Can live retained by this instance.
     */
    bool canLive = false;
    /**
     * @brief Can attached announced retained by this instance.
     */
    bool canAttachedAnnounced = false;

    // Stateful POP block overlay. Writes made by the Programmer are kept by
    // this virtual dongle and override replay data on later reads.
    /**
     * @brief Current selector retained by this instance.
     */
    std::array<unsigned char, 4> currentSelector{};
    /**
     * @brief Current selector valid retained by this instance.
     */
    bool currentSelectorValid = false;
    /**
     * @brief Stored blocks retained by this instance.
     */
    std::vector<StoredBlock> storedBlocks;
    /**
     * @brief Block write retained by this instance.
     */
    BlockWriteState blockWrite{};
    /**
     * @brief Block read retained by this instance.
     */
    BlockReadState blockRead{};
    /**
     * @brief Post write retained by this instance.
     */
    PostWriteState postWrite{};
    /**
     * @brief Pop reply header retained by this instance.
     */
    std::array<unsigned char, 4> popReplyHeader{{0xF2, 0x00, 0x06, 0x00}};
    /**
     * @brief State path retained by this instance.
     */
    std::string statePath;

    /**
     * @brief Scheduler wake event retained by this instance.
     */
    HANDLE schedulerWakeEvent = nullptr;
    /**
     * @brief Scheduler thread retained by this instance.
     */
    HANDLE schedulerThread = nullptr;
    /**
     * @brief Qpc frequency retained by this instance.
     */
    LARGE_INTEGER qpcFrequency{};

    /**
     * @brief Base dir retained by this instance.
     */
    std::string baseDir;
    /**
     * @brief Log path retained by this instance.
     */
    std::string logPath;
};
} // namespace detail_ftd2xx
