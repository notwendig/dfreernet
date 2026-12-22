/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../src/qt/HazardBlinkCycle.h"
#include <QSocketNotifier>
#include <QtTest>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>

namespace rnet::qt {
class HazardBlinkCycleTest;
}
