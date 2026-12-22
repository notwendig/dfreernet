/**
 * @file SeatingTest.h
 * @brief Seating test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for seating.
 */
class SeatingTest : public QObject {
    Q_OBJECT
    /**
     * @brief Verifies select using the test fixture.
     * @param selection Selection supplied by the caller.
     * @param code Protocol code or raw value.
     * @param now Monotonic current time in milliseconds.
     */
    void select(SeatingSelection &selection, unsigned code, qint64 now = 0);
  private slots:
    /**
     * @brief Verifies selection survives captured receiver debounce at every timer phase using the
     * test fixture.
     */
    void selectionSurvivesCapturedReceiverDebounceAtEveryTimerPhase();
    /**
     * @brief Verifies complete ics draw transactions confirm every captured function using the test
     * fixture.
     */
    void completeIcsDrawTransactionsConfirmEveryCapturedFunction();
    /**
     * @brief Verifies fresh confirmed selection clears old failure without resending using the test
     * fixture.
     */
    void freshConfirmedSelectionClearsOldFailureWithoutResending();
    /**
     * @brief Verifies pictures come from drawing commands rather than function numbers using the
     * test fixture.
     */
    void picturesComeFromDrawingCommandsRatherThanFunctionNumbers();
    /**
     * @brief Verifies confirmed configured selection stops at exactly one function using the test
     * fixture.
     */
    void confirmedConfiguredSelectionStopsAtExactlyOneFunction();
    /**
     * @brief Verifies captured selections using the test fixture.
     */
    void capturedSelections();
    /**
     * @brief Verifies all sixteen function codes and repeat confirmations using the test fixture.
     */
    void allSixteenFunctionCodesAndRepeatConfirmations();
    /**
     * @brief Verifies foot sides remain correct across wrap using the test fixture.
     */
    void footSidesRemainCorrectAcrossWrap();
    /**
     * @brief Verifies captured individual left foot does not need combined leg glyph using the test
     * fixture.
     */
    void capturedIndividualLeftFootDoesNotNeedCombinedLegGlyph();
    /**
     * @brief Verifies next previous wrap on sparse clamped chair using the test fixture.
     */
    void nextPreviousWrapOnSparseClampedChair();
    /**
     * @brief Verifies native wrap and single axis do not invent disabled functions using the test
     * fixture.
     */
    void nativeWrapAndSingleAxisDoNotInventDisabledFunctions();
    /**
     * @brief Verifies skips unmapped functions including clamped ends using the test fixture.
     */
    void skipsUnmappedFunctionsIncludingClampedEnds();
    /**
     * @brief Verifies missing or conflicting feedback stops without automatic wrap using the test
     * fixture.
     */
    void missingOrConflictingFeedbackStopsWithoutAutomaticWrap();
    /**
     * @brief Verifies requires completed transaction using the test fixture.
     */
    void requiresCompletedTransaction();
    /**
     * @brief Verifies rejects wrong source malformed conflict and timeout using the test fixture.
     */
    void rejectsWrongSourceMalformedConflictAndTimeout();
    /**
     * @brief Verifies blink updates do not become positions or change axis using the test fixture.
     */
    void blinkUpdatesDoNotBecomePositionsOrChangeAxis();
};
