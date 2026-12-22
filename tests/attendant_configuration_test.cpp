/**
 * @file attendant_configuration_test.cpp
 * @brief Attendant configuration test operations.
 */
#include "../qt_attendant/AttendantController.h"
#include "../qt_attendant/ConfigurationRead.h"
#include "../qt_attendant/ConfiguredNames.h"
#include "internal/attendant_configuration_test/functions.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
using namespace attendant;

QTEST_GUILESS_MAIN(ConfigurationTest)
