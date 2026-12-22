/**
 * @file attendant_tray_test.cpp
 * @brief Attendant tray test operations.
 */
#include "../qt_attendant/AttendantController.h"
#include "../qt_attendant/AttendantWindow.h"
#include "../qt_attendant/TrayController.h"
#include "internal/attendant_tray_test/functions.h"
#include <QAction>
#include <QApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QTranslator>
#include <QWidget>
#include <QtTest>

using namespace attendant;

QTEST_MAIN(TrayTest)
