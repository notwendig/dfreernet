/**
 * @file ConfigurationTest.h
 * @brief Configuration test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for configuration.
 */
class ConfigurationTest : public QObject {
    Q_OBJECT
    /**
     * @brief Verifies helper using the test fixture.
     * @param directory Directory supplied by the caller.
     * @param body Body supplied by the caller.
     * @return The helper result.
     */
    QString helper(QTemporaryDir &directory, const QByteArray &body);
    /**
     * @brief Verifies labels script using the test fixture.
     * @return The labels script result.
     */
    QByteArray labelsScript();
  private slots:
    /**
     * @brief Verifies softkey metadata is validated atomically using the test fixture.
     */
    void softkeyMetadataIsValidatedAtomically();
    /**
     * @brief Verifies cached names never bypass startup read or module readiness using the test
     * fixture.
     */
    void cachedNamesNeverBypassStartupReadOrModuleReadiness();
    /**
     * @brief Verifies loads fresh labels and only matching cached profile using the test fixture.
     */
    void loadsFreshLabelsAndOnlyMatchingCachedProfile();
    /**
     * @brief Verifies write request is rejected before any frame is forwarded using the test
     * fixture.
     */
    void writeRequestIsRejectedBeforeAnyFrameIsForwarded();
    /**
     * @brief Verifies incomplete read cannot publish names using the test fixture.
     */
    void incompleteReadCannotPublishNames();
    /**
     * @brief Verifies normal cancellation only forwards release using the test fixture.
     */
    void normalCancellationOnlyForwardsRelease();
    /**
     * @brief Verifies power off cancellation drops already queued requests using the test fixture.
     */
    void powerOffCancellationDropsAlreadyQueuedRequests();
    /**
     * @brief Verifies invalid name map is atomic and keeps user text using the test fixture.
     */
    void invalidNameMapIsAtomicAndKeepsUserText();
    /**
     * @brief Verifies seat display map is validated atomically using the test fixture.
     */
    void seatDisplayMapIsValidatedAtomically();
    /**
     * @brief Verifies explicit axis assignments exclude disabled and unspecified axes using the
     * test fixture.
     */
    void explicitAxisAssignmentsExcludeDisabledAndUnspecifiedAxes();
    /**
     * @brief Verifies ics uses actual order including previously unknown function slots using the
     * test fixture.
     */
    void icsUsesActualOrderIncludingPreviouslyUnknownFunctionSlots();
};
