/**
 * @file hazard_blink_cycle_test.cpp
 * @brief Hazard blink cycle test operations.
 */
#include "../src/qt/HazardBlinkCycle.h"
#include "internal/hazard_blink_cycle_test/functions.h"
#include <QSocketNotifier>
#include <QtTest>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>

QTEST_GUILESS_MAIN(rnet::qt::HazardBlinkCycleTest)
