/**
 * @file can_send_queue_test.cpp
 * @brief Can send queue test operations.
 */
#include "../src/qt/CanSendQueue.h"
#include "internal/can_send_queue_test/functions.h"
#include <QtTest>
#include <atomic>
#include <cerrno>
#include <sys/socket.h>
#include <unistd.h>

QTEST_APPLESS_MAIN(rnet::qt::CanSendQueueTest)
