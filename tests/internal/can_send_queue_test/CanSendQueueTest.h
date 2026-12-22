/**
 * @file CanSendQueueTest.h
 * @brief Can send queue test.
 */
#pragma once
#include "types.h"

namespace rnet::qt {
/**
 * @brief Regression fixture for can send queue.
 */
class CanSendQueueTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies serializes concurrent senders and reads using the test fixture.
     */
    void serializesConcurrentSendersAndReads();
};
} // namespace rnet::qt
