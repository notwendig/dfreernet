/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../catalog/RndDecoder.h"
#include "../../../runtime_resources.h"
#include "../../CanFrameTable.h"
#include "../../CanHeartbeatIndicator.h"
#include "../../CanViewControls.h"
#include "../../Filter.h"
#include "../../HazardBlinkCycle.h"
#include "../../Languages.h"
#include "../../ParameterValueEditor.h"
#include "../../Row.h"
#include "../../SettingsDialog.h"
#include "../../SleepInhibitor.h"
#include "../../TableModel.h"
#include "../../UiError.h"
#include "../../Window.h"
#include "../../controller_write_result.h"
#include "../../i18n.h"
#include "../../window.h"
#include "ui_clock_settings.h"
#include "ui_distance_dialog.h"
#include "ui_system_timers_dialog.h"
#include <QScopedValueRollback>
#include <QSocketNotifier>
#include <QtWidgets>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <set>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace rnet::qt::detail_window {
class ChangedValueDelegate;

/**
 * @brief System logs command shared by this implementation.
 */
inline constexpr unsigned systemLogsCommand = 32876;
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Diagnostics command shared by this implementation.
 */
inline constexpr unsigned diagnosticsCommand = 32965;
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Max system log entries shared by this implementation.
 */
inline constexpr unsigned maxSystemLogEntries = 32;
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Values shared by this implementation.
 */
inline constexpr unsigned Values = 40009,
                          Repository = 40010 /**< @brief Repository value or retained state. */,
                          Edit = 40011 /**< @brief Edit value or retained state. */,
                          Catalog = 40008 /**< @brief Catalog value or retained state. */,
                          Resources = 40001 /**< @brief Resources value or retained state. */,
                          Export = 40004 /**< @brief Export value or retained state. */;
} // namespace rnet::qt::detail_window

// namespace rnet::qt

namespace rnet::qt {
namespace detail_window {}
using namespace detail_window;

namespace detail_window {}
using namespace detail_window;
} // namespace rnet::qt
