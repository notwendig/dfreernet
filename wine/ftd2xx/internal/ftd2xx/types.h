/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "../../../common/CCANMsg.h"
#include "../../../common/CCANMsgResetTimer.h"
#include "../../../common/CPOPMsg.h"
#include "../../../common/CRawMsg.h"
#include "../../../common/CUSBMsg.h"
#include "../../../common/DongleIdentity.h"
#include "../../../common/RNetStream.h"
#include "../../../common/StreamState.h"
#include "../../_ft_device_list_info_node.h"
#include "../../ftd2xx_emu.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

namespace detail_ftd2xx {
struct WinSockApi;

struct ReplayRx;

struct ReplayStep;

struct ScheduledFrame;

struct PeriodicSource;

struct StoredBlock;

struct BlockWriteState;

struct BlockReadState;

struct PostWriteState;

struct Device;

using dongle_recovered::CRawMsg;

using dongle_recovered::CUSBMsg;

using dongle_recovered::CCANMsg;

/**
 * @brief K serial shared by this implementation.
 */
inline constexpr char kSerial[] = "RNET0200";
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K description shared by this implementation.
 */
inline constexpr char kDescription[] = "RNet Dongle";
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K device id shared by this implementation.
 */
inline constexpr DWORD kDeviceId = 0x0403E128u;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K library version shared by this implementation.
 */
inline constexpr DWORD kLibraryVersion = 0x00030208u;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K driver version shared by this implementation.
 */
inline constexpr DWORD kDriverVersion = 0x00021236u;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K async event marker shared by this implementation.
 */
inline constexpr char kAsyncEventMarker[] = "RNET-D2XX-ASYNC-EVENT-V29";
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K frame size shared by this implementation.
 */
inline constexpr size_t kFrameSize = 24;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K user area size shared by this implementation.
 */
inline constexpr size_t kUserAreaSize = 64;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy base port shared by this implementation.
 */
inline constexpr unsigned short kCanProxyBasePort = 39000;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy packet size shared by this implementation.
 */
inline constexpr size_t kCanProxyPacketSize = 20;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy hello shared by this implementation.
 */
inline constexpr unsigned char kCanProxyHello = 1;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy tx shared by this implementation.
 */
inline constexpr unsigned char kCanProxyTx = 2;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy rx shared by this implementation.
 */
inline constexpr unsigned char kCanProxyRx = 3;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can proxy hello ack shared by this implementation.
 */
inline constexpr unsigned char kCanProxyHelloAck = 4;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K write92 diag id shared by this implementation.
 */
inline constexpr char kWrite92DiagId[] = "RNET-WRITE92-DIAG-V1";
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief K can live timeout us v16 shared by this implementation.
 */
inline constexpr std::uint64_t kCanLiveTimeoutUsV16 = 250000u;
} // namespace detail_ftd2xx

namespace detail_ftd2xx {}
using namespace detail_ftd2xx;
namespace detail_ftd2xx {}
using namespace detail_ftd2xx;
