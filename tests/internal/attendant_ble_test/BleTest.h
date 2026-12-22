/**
 * @file BleTest.h
 * @brief Ble test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for ble.
 */
class BleTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Key retained by this instance.
     */
    const QByteArray key_ = QByteArray::fromHex("00112233445566778899aabbccddeeff");
    /**
     * @brief Challenge retained by this instance.
     */
    QByteArray challenge_;
    /**
     * @brief Verifies state using the test fixture.
     * @param bridge Bridge supplied by the caller.
     * @return The state result.
     */
    static ble::Status state(BleBridge &bridge);
    /**
     * @brief Verifies send using the test fixture.
     * @param bridge Bridge supplied by the caller.
     * @param sequence Keyboard shortcut or monotonic message sequence.
     * @param op Op supplied by the caller.
     * @param x Horizontal joystick value.
     * @param y Vertical joystick value.
     * @param speed Requested speed setting.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool send(BleBridge &bridge, quint32 &sequence, ble::Operation op, int x = 0, int y = 0,
              int speed = 0);
  private slots:
    /**
     * @brief Verifies android wire vectors using the test fixture.
     */
    void androidWireVectors();
    /**
     * @brief Verifies session requires key freshness generation and increasing sequence using the
     * test fixture.
     */
    void sessionRequiresKeyFreshnessGenerationAndIncreasingSequence();
    /**
     * @brief Verifies duplicate peripheral connection signals preserve the session using the test
     * fixture.
     */
    void duplicatePeripheralConnectionSignalsPreserveTheSession();
    /**
     * @brief Verifies rejects malformed axes opcodes speeds and status using the test fixture.
     */
    void rejectsMalformedAxesOpcodesSpeedsAndStatus();
    /**
     * @brief Verifies command mac rejects tampering and ticks can wrap using the test fixture.
     */
    void commandMacRejectsTamperingAndTicksCanWrap();
    /**
     * @brief Verifies metadata is bounded ordered and expires using the test fixture.
     */
    void metadataIsBoundedOrderedAndExpires();
    /**
     * @brief Verifies key file is private persistent and validated using the test fixture.
     */
    void keyFileIsPrivatePersistentAndValidated();
    /**
     * @brief Verifies remote controls whole offline bgm and local heartbeat cannot override using
     * the test fixture.
     */
    void remoteControlsWholeOfflineBgmAndLocalHeartbeatCannotOverride();
    /**
     * @brief Verifies remote cannot move an axis without assigned graphic using the test fixture.
     */
    void remoteCannotMoveAnAxisWithoutAssignedGraphic();
    /**
     * @brief Verifies remote timeout and disconnect return without local timer keeping it alive
     * using the test fixture.
     */
    void remoteTimeoutAndDisconnectReturnWithoutLocalTimerKeepingItAlive();
};
