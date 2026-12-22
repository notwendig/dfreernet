/**
 * @file ResumeTest.h
 * @brief Resume test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for resume.
 */
class ResumeTest : public QObject {
    Q_OBJECT
    /**
     * @brief Verifies profile using the test fixture.
     * @return The profile result.
     */
    static QJsonObject profile();
    /**
     * @brief Verifies fingerprint using the test fixture.
     * @param r R supplied by the caller.
     * @return The fingerprint result.
     */
    static QStringList fingerprint(RegisteredResume &r);
    /**
     * @brief Verifies identities using the test fixture.
     * @param r R supplied by the caller.
     * @return The identities result.
     */
    static QStringList identities(RegisteredResume &r);
    /**
     * @brief Verifies configuration using the test fixture.
     * @param r R supplied by the caller.
     * @return The configuration result.
     */
    static QStringList configuration(RegisteredResume &r);
  private slots:
    /**
     * @brief Verifies verified existing assignment activates without registration or takeover using
     * the test fixture.
     */
    void verifiedExistingAssignmentActivatesWithoutRegistrationOrTakeover();
    /**
     * @brief Verifies jsm eeprom proves registration when opaque readbacks change using the test
     * fixture.
     */
    void jsmEepromProvesRegistrationWhenOpaqueReadbacksChange();
    /**
     * @brief Verifies jsm read is opt in and rejects other programmers or wrong targets using the
     * test fixture.
     */
    void jsmReadIsOptInAndRejectsOtherProgrammersOrWrongTargets();
    /**
     * @brief Verifies fingerprint must match and repeat using the test fixture.
     */
    void fingerprintMustMatchAndRepeat();
    /**
     * @brief Verifies registered node identity must match using the test fixture.
     */
    void registeredNodeIdentityMustMatch();
    /**
     * @brief Verifies other clients and partial replies cannot advance using the test fixture.
     */
    void otherClientsAndPartialRepliesCannotAdvance();
    /**
     * @brief Verifies conflicting slot zero stops before activation using the test fixture.
     */
    void conflictingSlotZeroStopsBeforeActivation();
    /**
     * @brief Verifies config timeout and cancellation release only our read session using the test
     * fixture.
     */
    void configTimeoutAndCancellationReleaseOnlyOurReadSession();
    /**
     * @brief Verifies rejected open does not release another session using the test fixture.
     */
    void rejectedOpenDoesNotReleaseAnotherSession();
    /**
     * @brief Verifies changed configuration and assignments are rejected using the test fixture.
     */
    void changedConfigurationAndAssignmentsAreRejected();
    /**
     * @brief Verifies changed parameter signature or flags cannot activate using the test fixture.
     */
    void changedParameterSignatureOrFlagsCannotActivate();
};
