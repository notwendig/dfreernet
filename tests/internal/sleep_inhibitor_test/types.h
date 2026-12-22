/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../src/qt/SleepInhibitor.h"
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusUnixFileDescriptor>
#include <QtTest>
#include <fcntl.h>
#include <unistd.h>

class FakeIdle;
class SleepTest;

using namespace rnet::qt;
