/**
 * @file SeatingTest.cpp
 * @brief Seating test.
 */
#include "SeatingTest.h"
#include "functions.h"

void SeatingTest::select(SeatingSelection &selection, unsigned code, qint64 now) {
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), now);
    selection.receive(0x0c180401, QByteArray::fromHex(QByteArray::number(code, 16) + "0101"),
                      now + 20);
    selection.receive(0x0c180401, QByteArray::fromHex("300101"), now + 40);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), now + 60);
}

void SeatingTest::selectionSurvivesCapturedReceiverDebounceAtEveryTimerPhase() {
    // Replay the observed receiver requirement, independently of the UI
    // timer: deflection must persist for 175 ms, then the drawing follows.
    for (int direction : {-1, 1})
        for (int phase = 0; phase < 50; ++phase) {
            SeatingNavigation navigation;
            QVERIFY(navigation.start(direction, SeatAxis::Lift, phase));
            qint64 replyAt = -1;
            int selected = 0;
            bool receiverAccepted = false;
            for (qint64 now = phase; now < phase + 1500 && navigation.busy(); ++now) {
                if (now % 50 == 0)
                    navigation.tick(now);
                if (!receiverAccepted && navigation.x() != 0 && now - phase >= 175) {
                    receiverAccepted = true;
                    replyAt = now + 160;
                }
                if (replyAt >= 0 && now == replyAt) {
                    navigation.confirm(SeatAxis::Backrest, now);
                    ++selected;
                }
            }
            QVERIFY(receiverAccepted);
            QCOMPARE(selected, 1);
            QVERIFY(!navigation.busy());
            QVERIFY(!navigation.failed());
            QCOMPARE(navigation.x(), 0);
        }
}

void SeatingTest::completeIcsDrawTransactionsConfirmEveryCapturedFunction() {
    const QList<QByteArray> blocks = {"200101 300101 010101 370101 380101",
                                      "210101 300101 000101 320101 310101",
                                      "220101 300101 010101 030101 000101 330101 340101",
                                      "230101 300101 3A0101 390101",
                                      "2D0101 300101 030101 3B0101 3C0101",
                                      "2E0101 020101 3A0101 390101 340101",
                                      "2F0101 030101 3A0101 390101 340101",
                                      "2A0101 300101 010101 030101 000101 350101 810101",
                                      "2B0101 300101 010101 030101 000101 350101 820101",
                                      "240101 300101 010101 030101 000101 400101",
                                      "250101 300101 010101 030101 000101 410101",
                                      "260101 300101 010101 030101 000101 420101"};
    const QList<unsigned> pictures = {36, 1, 7, 24, 24, 16, 8, 29, 29, 29, 29, 29};
    SeatingSelection selection;
    qint64 time = 0;
    quint64 revision = 0;
    int index = 0;
    for (const auto &block : blocks) {
        selection.receive(0x0c180400, QByteArray::fromHex("0202"), time);
        time += 20;
        for (const auto &token : block.split(' ')) {
            selection.receive(0x0c180401, QByteArray::fromHex(token), time);
            time += 22;
        }
        selection.receive(0x0c180400, QByteArray::fromHex("0201"), time);
        QCOMPARE(seatAxisCode(selection.axis()), block.left(2).toUInt(nullptr, 16));
        QCOMPARE(selection.revision(), ++revision);
        QCOMPARE(selection.pictureMask(), pictures[index++]);
        time += 100;
    }
}

void SeatingTest::freshConfirmedSelectionClearsOldFailureWithoutResending() {
    SeatingNavigation navigation;
    navigation.setAllowedAxes({int(SeatAxis::Lift), int(SeatAxis::Backrest)});
    QVERIFY(navigation.start(1, SeatAxis::Lift, 0));
    navigation.tick(150);
    navigation.tick(1000);
    QVERIFY(navigation.failed());
    navigation.confirm(SeatAxis::Unknown, 1100);
    QVERIFY(navigation.failed());
    navigation.confirm(SeatAxis::Tilt, 1200);
    QVERIFY(navigation.failed());
    navigation.confirm(SeatAxis::Backrest, 1300);
    QVERIFY(!navigation.failed());
    QVERIFY(!navigation.busy());
    QCOMPARE(navigation.x(), 0);
}

void SeatingTest::picturesComeFromDrawingCommandsRatherThanFunctionNumbers() {
    SeatingSelection selection;
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 0);
    for (const auto token : {"2C0101", "370101", "380101"})
        selection.receive(0x0c180401, QByteArray::fromHex(token), 20);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 50);
    QCOMPARE(seatAxisCode(selection.axis()), 0x2cu);
    QCOMPARE(selection.pictureMask(), 36u);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 100);
    for (const auto token : {"2C0101", "310101", "320101"})
        selection.receive(0x0c180401, QByteArray::fromHex(token), 120);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 150);
    QCOMPARE(seatAxisCode(selection.axis()), 0x2cu);
    QCOMPARE(selection.pictureMask(), 1u);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 160);
    for (const auto token : {"2C0101", "310101", "320101", "370101", "380101"})
        selection.receive(0x0c180401, QByteArray::fromHex(token), 170);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 190);
    QCOMPARE(selection.pictureMask(), 37u); // combined primitives, same function
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 200);
    selection.receive(0x0c180401, QByteArray::fromHex("2C0101"), 220);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 250);
    QCOMPARE(selection.pictureMask(), 0u); // no inferred fallback picture
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 300);
    for (const auto token : {"2C0101", "310101", "320101", "7F0101"})
        selection.receive(0x0c180401, QByteArray::fromHex(token), 320);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 350);
    QCOMPARE(selection.pictureMask(), 0u);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 400);
    for (const auto token : {"2C0101", "310101", "320101", "320100"})
        selection.receive(0x0c180401, QByteArray::fromHex(token), 420);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 450);
    QCOMPARE(selection.pictureMask(), 0u);
}

void SeatingTest::confirmedConfiguredSelectionStopsAtExactlyOneFunction() {
    SeatingNavigation navigation;
    navigation.setAllowedAxes({int(SeatAxis::Lift), int(SeatAxis::Backrest), int(SeatAxis::Tilt)});
    QVERIFY(navigation.start(1, SeatAxis::Lift, 0));
    navigation.confirm(SeatAxis::Backrest, 20);
    navigation.tick(250);
    navigation.tick(350);
    QVERIFY(!navigation.busy());
    QVERIFY(!navigation.failed());
    QCOMPARE(navigation.x(), 0);
}

void SeatingTest::capturedSelections() {
    SeatingSelection selection;
    const unsigned codes[] = {0x20, 0x21, 0x22, 0x23, 0x2d, 0x2f, 0x2e};
    for (int i = 0; i < 7; ++i) {
        select(selection, codes[i]);
        QCOMPARE(int(selection.axis()), i);
    }
}

void SeatingTest::allSixteenFunctionCodesAndRepeatConfirmations() {
    SeatingSelection selection;
    quint64 revision = 0;
    for (unsigned code = 0x20; code <= 0x2f; ++code) {
        select(selection, code);
        QCOMPARE(seatAxisCode(selection.axis()), code);
        QCOMPARE(selection.revision(), ++revision);
        select(selection, code, 100);
        QCOMPARE(selection.revision(), ++revision);
    }
    selection.reset();
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    QCOMPARE(selection.revision(), revision);
}

void SeatingTest::footSidesRemainCorrectAcrossWrap() {
    SeatingSelection selection;
    qint64 now = 0;
    for (int pass = 0; pass < 4; ++pass) {
        select(selection, pass % 2 ? 0x26 : 0x20, now);
        now += 200;
        for (unsigned code :
             (pass % 2 ? QList<unsigned>{0x2f, 0x2e} : QList<unsigned>{0x2e, 0x2f})) {
            selection.receive(0x0c180400, QByteArray::fromHex("0202"), now);
            selection.receive(0x0c180401,
                              QByteArray::fromHex(QByteArray::number(code, 16) + "0101"), now + 10);
            selection.receive(0x0c180401, QByteArray::fromHex(code == 0x2e ? "020101" : "030101"),
                              now + 20);
            selection.receive(0x0c180401, QByteArray::fromHex("3A0101"), now + 30);
            selection.receive(0x0c180401, QByteArray::fromHex("390101"), now + 40);
            selection.receive(0x0c180401, QByteArray::fromHex("340101"), now + 50);
            selection.receive(0x0c180400, QByteArray::fromHex("0201"), now + 60);
            QCOMPARE(selection.axis(),
                     code == 0x2e ? SeatAxis::LeftFootplate : SeatAxis::RightFootplate);
            QCOMPARE(selection.pictureMask(), code == 0x2e ? 16u : 8u);
            QCOMPARE(seatAxisCode(selection.axis()), code);
            now += 200;
        }
    }
}

void SeatingTest::capturedIndividualLeftFootDoesNotNeedCombinedLegGlyph() {
    SeatingSelection selection;
    qint64 now = 0;
    // Passive captures: either individual foot can omit 39. Repeat in
    // both orders and use an unrelated selector to check picture decoding
    // is driven by primitives, not a function-number fallback.
    for (unsigned code : {0x2fu, 0x2eu, 0x20u, 0x2eu, 0x2fu, 0x2eu, 0x2cu}) {
        const bool left = code != 0x2f;
        selection.receive(0x0c180400, QByteArray::fromHex("0202"), now);
        selection.receive(0x0c180401, QByteArray::fromHex(QByteArray::number(code, 16) + "0101"),
                          now + 10);
        const auto primitives =
            left ? QByteArray("020101 3A0101 340101") : QByteArray("030101 3A0101 340101");
        for (const auto &token : primitives.split(' '))
            selection.receive(0x0c180401, QByteArray::fromHex(token), now + 20);
        selection.receive(0x0c180400, QByteArray::fromHex("0201"), now + 30);
        QCOMPARE(seatAxisCode(selection.axis()), code);
        QCOMPARE(selection.pictureMask(), left ? 16u : 8u);
        now += 100;
    }
    for (const auto &primitives :
         {QByteArray("020101 3A0101"), QByteArray("020101 340101"),
          QByteArray("020101 030101 3A0101 340101"), QByteArray("020101 3A0101 340101 550101")}) {
        selection.receive(0x0c180400, QByteArray::fromHex("0202"), now);
        selection.receive(0x0c180401, QByteArray::fromHex("2E0101"), now + 10);
        for (const auto &token : primitives.split(' '))
            selection.receive(0x0c180401, QByteArray::fromHex(token), now + 20);
        selection.receive(0x0c180400, QByteArray::fromHex("0201"), now + 30);
        QCOMPARE(selection.pictureMask(), 0u);
        now += 100;
    }
}

void SeatingTest::nextPreviousWrapOnSparseClampedChair() {
    const QList<SeatAxis> enabled{SeatAxis::Lift, SeatAxis::Tilt, SeatAxis::Function8,
                                  SeatAxis::LeftFootplate};
    for (int direction : {-1, 1})
        for (int start = 0; start < enabled.size(); ++start) {
            SeatingNavigation navigation;
            int current = start, lastX = 0, pulses = 0;
            QVERIFY(navigation.start(direction, enabled[current], 0));
            for (qint64 time = 0; time < 20000 && navigation.busy(); time += 50) {
                const int x = navigation.x();
                if (x && !lastX) {
                    current = qBound(0, current + (x > 0 ? 1 : -1), int(enabled.size()) - 1);
                    navigation.confirm(enabled[current], time);
                    ++pulses;
                }
                lastX = x;
                navigation.tick(time);
            }
            QVERIFY(!navigation.busy());
            QVERIFY(!navigation.failed());
            QCOMPARE(navigation.x(), 0);
            QCOMPARE(current, (start + direction + enabled.size()) % enabled.size());
            QVERIFY(pulses <= enabled.size() + 1);
        }
}

void SeatingTest::nativeWrapAndSingleAxisDoNotInventDisabledFunctions() {
    for (int count : {1, 16})
        for (int direction : {-1, 1}) {
            SeatingNavigation navigation;
            int current = direction > 0 ? count - 1 : 0, lastX = 0, pulses = 0;
            const int expected = (current + direction + count) % count;
            QVERIFY(navigation.start(direction, SeatAxis(current), 0));
            for (qint64 time = 0; time < 20000 && navigation.busy(); time += 50) {
                int x = navigation.x();
                if (x && !lastX) {
                    current = (current + (x > 0 ? 1 : count - 1)) % count;
                    navigation.confirm(SeatAxis(current), time);
                    ++pulses;
                }
                lastX = x;
                navigation.tick(time);
            }
            QVERIFY(!navigation.busy());
            QVERIFY(!navigation.failed());
            QCOMPARE(current, expected);
            QVERIFY(pulses <= 2);
        }
}

void SeatingTest::skipsUnmappedFunctionsIncludingClampedEnds() {
    for (const auto &mapped :
         {QSet<int>{1, 4, 8}, QSet<int>{0, 15}, QSet<int>{7}, QSet<int>{0}, QSet<int>{15}})
        for (bool wrap : {false, true})
            for (int direction : {-1, 1})
                for (int start = 0; start < 16; ++start) {
                    SeatingNavigation navigation;
                    QSet<int> allowed;
                    for (int index : mapped)
                        allowed.insert(int(seatAxisFromCode(32 + index)));
                    navigation.setAllowedAxes(allowed);
                    int expected = start;
                    do {
                        expected = (expected + direction + 16) % 16;
                    } while (!mapped.contains(expected));
                    int current = start, lastX = 0;
                    QVERIFY(navigation.start(direction, seatAxisFromCode(32 + current), 0));
                    for (qint64 time = 0; time < 20000 && navigation.busy(); time += 50) {
                        const int x = navigation.x();
                        if (x && !lastX) {
                            current = wrap ? (current + (x > 0 ? 1 : 15)) % 16
                                           : qBound(0, current + (x > 0 ? 1 : -1), 15);
                            navigation.confirm(seatAxisFromCode(32 + current), time);
                        }
                        lastX = x;
                        navigation.tick(time);
                    }
                    QVERIFY2(!navigation.failed(),
                             qPrintable(QString("start=%1 direction=%2 wrap=%3")
                                            .arg(start)
                                            .arg(direction)
                                            .arg(wrap)));
                    QVERIFY(!navigation.busy());
                    QCOMPARE(navigation.x(), 0);
                    QCOMPARE(current, expected);
                }
    SeatingNavigation navigation;
    navigation.setAllowedAxes({});
    QVERIFY(!navigation.start(1, SeatAxis::Lift, 0));
    navigation.setAllowedAxes({int(SeatAxis::Tilt)});
    QVERIFY(navigation.start(1, SeatAxis::Unknown, 0));
    navigation.confirm(SeatAxis::Backrest, 10);
    navigation.tick(250);
    navigation.tick(350);
    QVERIFY(navigation.busy());
    navigation.tick(600);
    QCOMPARE(navigation.x(), 0);
    navigation.tick(1350);
    QVERIFY(navigation.failed());
}

void SeatingTest::missingOrConflictingFeedbackStopsWithoutAutomaticWrap() {
    SeatingNavigation navigation;
    QVERIFY(navigation.start(1, SeatAxis::Lift, 0));
    navigation.tick(250);
    QCOMPARE(navigation.x(), 0);
    navigation.tick(1000);
    QVERIFY(navigation.failed());
    QVERIFY(!navigation.busy());
    QCOMPARE(navigation.x(), 0);
    navigation.confirm(SeatAxis::Tilt, 1500);
    navigation.tick(2000);
    QVERIFY(!navigation.busy());
    QVERIFY(navigation.start(1, SeatAxis::Lift, 3000));
    navigation.confirm(SeatAxis::Backrest, 3010);
    navigation.confirm(SeatAxis::Tilt, 3020);
    QVERIFY(navigation.failed());
    QCOMPARE(navigation.x(), 0);
    QVERIFY(navigation.start(-1, SeatAxis::Lift, 4000));
    navigation.cancel();
    navigation.confirm(SeatAxis::Backrest, 4500);
    navigation.tick(5000);
    QVERIFY(!navigation.busy());
    QCOMPARE(navigation.x(), 0);
    QVERIFY(navigation.start(1, SeatAxis::Lift, 6000));
    navigation.confirm(SeatAxis::Backrest, 7000);
    QVERIFY(!navigation.busy());
    QVERIFY(!navigation.failed());
    QCOMPARE(navigation.x(), 0); // late confirmation never resumes selection pulses
}

void SeatingTest::requiresCompletedTransaction() {
    SeatingSelection selection;
    selection.receive(0x0c180401, QByteArray::fromHex("210101"), 0);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 20);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    select(selection, 0x20);
    QCOMPARE(selection.axis(), SeatAxis::Lift);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 100);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    selection.receive(0x0c180401, QByteArray::fromHex("210101"), 120);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 140);
    QCOMPARE(selection.axis(), SeatAxis::Backrest);
}

void SeatingTest::rejectsWrongSourceMalformedConflictAndTimeout() {
    SeatingSelection selection;
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 0);
    selection.receive(0x0c180501, QByteArray::fromHex("210101"), 10);
    selection.receive(0x0c180401, QByteArray::fromHex("2101"), 20);
    selection.receive(0x0c180401, QByteArray::fromHex("210100"), 30);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 40);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 100);
    selection.receive(0x0c180401, QByteArray::fromHex("210101"), 120);
    selection.receive(0x0c180401, QByteArray::fromHex("220101"), 130);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 140);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    select(selection, 0x22, 200);
    QCOMPARE(selection.axis(), SeatAxis::Tilt);
    selection.receive(0x0c180400, QByteArray::fromHex("0202"), 1000);
    selection.receive(0x0c180401, QByteArray::fromHex("230101"), 1100);
    selection.receive(0x0c180400, QByteArray::fromHex("0201"), 2100);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
}

void SeatingTest::blinkUpdatesDoNotBecomePositionsOrChangeAxis() {
    SeatingSelection selection;
    select(selection, 0x23);
    for (int i = 0; i < 20; ++i) {
        selection.receive(0x0c180401, QByteArray::fromHex(i % 2 ? "030101" : "030100"),
                          100 + i * 400);
        selection.receive(0x0c180400, QByteArray::fromHex("0201"), 120 + i * 400);
        QCOMPARE(selection.axis(), SeatAxis::Legrest);
    }
    select(selection, 0x40, 9000);
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
    select(selection, 0x2d, 10000);
    selection.reset();
    QCOMPARE(selection.axis(), SeatAxis::Unknown);
}
