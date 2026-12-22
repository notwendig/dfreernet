/**
 * @file preferences_test.cpp
 * @brief Preferences test operations.
 */
#include "../src/qt/AppSettings.h"
#include "../src/qt/CanHeartbeatIndicator.h"
#include "../src/qt/Languages.h"
#include "../src/qt/RnetClockValue.h"
#include "../src/qt/SettingsDialog.h"
#include "../src/qt/UiError.h"
#include "../src/qt/app_settings.h"
#include "../src/qt/i18n.h"
#include "../src/qt/rnet_clock.h"
#include "internal/preferences_test/functions.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSocketNotifier>
#include <QtTest>
#include <QtWidgets>
#include <cstring>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
using namespace rnet::qt;

QTEST_MAIN(PreferencesTest)
