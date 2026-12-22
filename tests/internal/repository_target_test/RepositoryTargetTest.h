/**
 * @file RepositoryTargetTest.h
 * @brief Repository target test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for repository target.
 */
class RepositoryTargetTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Before retained by this instance.
     */
    RepositoryFile before_, after_ /**< @brief After value or retained state. */;
  private slots:
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies unique target programs and reads back on its verified node using the test
     * fixture.
     */
    void uniqueTargetProgramsAndReadsBackOnItsVerifiedNode();
    /**
     * @brief Verifies ambiguous stale and incomplete baselines never allocate using the test
     * fixture.
     */
    void ambiguousStaleAndIncompleteBaselinesNeverAllocate();
    /**
     * @brief Verifies readback waits for foreign client without repeating write or releasing it
     * using the test fixture.
     */
    void readbackWaitsForForeignClientWithoutRepeatingWriteOrReleasingIt();
    /**
     * @brief Verifies other acquire rejections and late read errors remain unverified using the
     * test fixture.
     */
    void otherAcquireRejectionsAndLateReadErrorsRemainUnverified();
    /**
     * @brief Verifies only initial silence and known absent repository are skipped using the test
     * fixture.
     */
    void onlyInitialSilenceAndKnownAbsentRepositoryAreSkipped();
    /**
     * @brief Verifies write confirmation must match target node and file count using the test
     * fixture.
     */
    void writeConfirmationMustMatchTargetNodeAndFileCount();
};
