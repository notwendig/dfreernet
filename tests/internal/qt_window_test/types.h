/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../src/qt/AppSettings.h"
#include "../../../src/qt/CanFrameTable.h"
#include "../../../src/qt/CanHeartbeatIndicator.h"
#include "../../../src/qt/CanViewControls.h"
#include "../../../src/qt/Filter.h"
#include "../../../src/qt/HazardBlinkCycle.h"
#include "../../../src/qt/Languages.h"
#include "../../../src/qt/ParameterValueEditor.h"
#include "../../../src/qt/Row.h"
#include "../../../src/qt/TableModel.h"
#include "../../../src/qt/UiError.h"
#include "../../../src/qt/Window.h"
#include "../../../src/qt/app_settings.h"
#include "../../../src/qt/i18n.h"
#include "../../../src/qt/window.h"
#include <QtTest>
#include <QtWidgets>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <memory>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace rnet::qt {
class WindowTest;
}
