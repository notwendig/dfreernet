/**
 * @file HazardBlinkCycleTest.h
 * @brief Hazard blink cycle test.
 */
#pragma once
#include "types.h"

namespace rnet::qt {
/**
 * @brief Regression fixture for hazard blink cycle.
 */
class HazardBlinkCycleTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies configurable timing is validated and finishes pending pair using the test
     * fixture.
     */
    void configurableTimingIsValidatedAndFinishesPendingPair();
    /**
     * @brief Verifies missing heartbeat stops without auto resume using the test fixture.
     */
    void missingHeartbeatStopsWithoutAutoResume();
    /**
     * @brief Verifies starts immediately and pairs toggles using the test fixture.
     */
    void startsImmediatelyAndPairsToggles();
    /**
     * @brief Verifies pause and destruction finish pending pair using the test fixture.
     */
    void pauseAndDestructionFinishPendingPair();
    /**
     * @brief Verifies send failures never retry using the test fixture.
     */
    void sendFailuresNeverRetry();
    /**
     * @brief Verifies real pair on private vcan using the test fixture.
     */
    void realPairOnPrivateVcan();
};
} // namespace rnet::qt
