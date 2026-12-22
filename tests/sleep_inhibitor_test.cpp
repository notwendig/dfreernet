/**
 * @file sleep_inhibitor_test.cpp
 * @brief Sleep inhibitor test operations.
 */
#include "../src/qt/SleepInhibitor.h"
#include "internal/sleep_inhibitor_test/functions.h"
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusUnixFileDescriptor>
#include <QtTest>
#include <fcntl.h>
#include <unistd.h>
using namespace rnet::qt;

QTEST_GUILESS_MAIN(SleepTest)
