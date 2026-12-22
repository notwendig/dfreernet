/**
 * @file RemoteUiTest.h
 * @brief Remote ui test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for remote ui.
 */
class RemoteUiTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies joystick outside press cannot drive in the offline remote using the test
     * fixture.
     */
    void joystickOutsidePressCannotDriveInTheOfflineRemote();
    /**
     * @brief Verifies disconnected does not enable control using the test fixture.
     */
    void disconnectedDoesNotEnableControl();
    /**
     * @brief Verifies complete offline ui with explicit take return pause and seat selection using
     * the test fixture.
     */
    void completeOfflineUiWithExplicitTakeReturnPauseAndSeatSelection();
};
