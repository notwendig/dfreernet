/**
 * @file attendant_ble_test.cpp
 * @brief Attendant ble test operations.
 */
#include "../qt_attendant/AttendantController.h"
#include "../qt_attendant/BleBridge.h"
#include "../qt_attendant/ble/Command.h"
#include "../qt_attendant/ble/Reassembly.h"
#include "../qt_attendant/ble/Session.h"
#include "../qt_attendant/ble/Status.h"
#include "../qt_attendant/ble_protocol.h"
#include "internal/attendant_ble_test/functions.h"
#include <QFileInfo>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
using namespace attendant;

QTEST_GUILESS_MAIN(BleTest)
