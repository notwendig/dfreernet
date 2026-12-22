/**
 * @file RepositoryTargetTest.cpp
 * @brief Repository target test.
 */
#include "RepositoryTargetTest.h"
#include "functions.h"

void RepositoryTargetTest::initTestCase() {
    const auto document = RnetDocument::read(bundled_default_document());
    const auto found = std::find_if(document.files.begin(), document.files.end(),
                                    [](const auto &file) { return file.id == 0x10006; });
    QVERIFY(found != document.files.end());
    before_ = *found;
    QCOMPARE(before_.version, 22u);
    QCOMPARE(before_.data.size(), std::size_t(623));
    before_.data[16] = 0;
    fixCommon(before_.data);
    after_ = before_;
    after_.data[16] = 1;
    fixCommon(after_.data);
    validate_pid68_change(before_, after_);
}

void RepositoryTargetTest::uniqueTargetProgramsAndReadsBackOnItsVerifiedNode() {
    for (unsigned node : {2u, 3u}) {
        std::atomic<bool> cancel{false};
        Bus bus(before_, after_, cancel);
        bus.presentTwo = node == 2;
        bus.presentThree = node == 3;
        const auto target = find_repository_target(bus, cancel, {before_});
        QCOMPARE(target.node, node);
        QCOMPARE(target.fresh.size(), std::size_t(1));
        QVERIFY(target.fresh[0].data == before_.data);
        QCOMPARE(bus.two.allocations + bus.three.allocations, 0u);
        bus.readOnly = false;
        bool backed = false;
        const auto result =
            CanRepositoryWriter(bus, cancel, target.node)
                .program(before_, after_, [&](const auto &, const auto &) { backed = true; });
        QVERIFY(backed);
        QVERIFY(result.readback_verified);
        QVERIFY(result.readback.data == after_.data);
        QCOMPARE(bus.two.commits + bus.three.commits, 1u);
        QCOMPARE((node == 2 ? bus.two : bus.three).commits, 1u);
        QCOMPARE(bus.two.owner + bus.three.owner, 0u);
    }
}

void RepositoryTargetTest::ambiguousStaleAndIncompleteBaselinesNeverAllocate() {
    for (int scenario = 0; scenario < 3; ++scenario) {
        std::atomic<bool> cancel{false};
        Bus bus(before_, after_, cancel);
        bus.presentThree = true;
        bus.presentTwo = scenario == 0;
        if (scenario == 1) {
            bus.three.file = after_;
        }
        auto expected = std::vector<RepositoryFile>{before_};
        if (scenario == 2) {
            auto absent = before_;
            absent.id = 0x10007;
            expected.push_back(absent);
        }
        QVERIFY_EXCEPTION_THROWN(find_repository_target(bus, cancel, expected), std::runtime_error);
        QCOMPARE(bus.two.allocations + bus.three.allocations, 0u);
        QCOMPARE(bus.two.commits + bus.three.commits, 0u);
        QCOMPARE(bus.two.owner + bus.three.owner, 0u);
    }
}

void RepositoryTargetTest::readbackWaitsForForeignClientWithoutRepeatingWriteOrReleasingIt() {
    for (unsigned node : {2u, 3u}) {
        std::atomic<bool> cancel{false};
        ReadbackRacePeer peer(before_, after_, cancel);
        peer.node = node;
        auto result = CanRepositoryWriter(peer, cancel, node)
                          .program(before_, after_, [](const auto &, const auto &) {});
        QVERIFY(result.commit_acknowledged);
        QVERIFY(result.readback_verified);
        QVERIFY(result.readback.data == after_.data);
        QCOMPARE(peer.allocations, 1u);
        QCOMPARE(peer.commits, 1u);
        QCOMPARE(peer.acquireAttempts, 2u);
        QCOMPARE(peer.foreignPolls, 3u);
        QCOMPARE(peer.foreignReleases, 0u);
        QCOMPARE(peer.owner, 0u);
    }
}

void RepositoryTargetTest::otherAcquireRejectionsAndLateReadErrorsRemainUnverified() {
    for (bool late : {false, true}) {
        std::atomic<bool> cancel{false};
        ReadbackRacePeer peer(before_, after_, cancel);
        peer.node = 3;
        peer.denial = 0x27;
        peer.lateReleaseDenial = late;
        bool caught = false;
        try {
            CanRepositoryWriter(peer, cancel, 3)
                .program(before_, after_, [](const auto &, const auto &) {});
        } catch (const ControllerReadbackError &error) {
            caught = true;
            QVERIFY(error.commit_acknowledged);
        }
        QVERIFY(caught);
        QCOMPARE(peer.commits, 1u);
        QCOMPARE(peer.allocations, 1u);
        QCOMPARE(peer.acquireAttempts, 1u);
        QCOMPARE(peer.foreignReleases, 0u);
        if (!late)
            QCOMPARE(peer.owner, 0x11u);
    }
}

void RepositoryTargetTest::onlyInitialSilenceAndKnownAbsentRepositoryAreSkipped() {
    std::atomic<bool> cancel{false};
    Bus silent(before_, after_, cancel);
    silent.silentTwo = true;
    silent.presentThree = true;
    QCOMPARE(find_repository_target(silent, cancel, {before_}).node, 3u);
    Bus unexpected(before_, after_, cancel);
    unexpected.statusAbort = 0x21;
    unexpected.presentThree = true;
    QVERIFY_EXCEPTION_THROWN(find_repository_target(unexpected, cancel, {before_}), PopRejected);
    QCOMPARE(unexpected.requests.size(), std::size_t(1));
    Bus interrupted(before_, after_, cancel);
    interrupted.presentTwo = true;
    interrupted.failTransfer = true;
    QVERIFY_EXCEPTION_THROWN(find_repository_target(interrupted, cancel, {before_}),
                             CanResponseTimeout);
    QCOMPARE(interrupted.three.tx.size(), std::size_t(0));
    QCOMPARE(interrupted.two.owner, 0u);
    Bus busy(before_, after_, cancel);
    busy.presentTwo = busy.presentThree = true;
    busy.two.owner = 7;
    QVERIFY_EXCEPTION_THROWN(find_repository_target(busy, cancel, {before_}), std::runtime_error);
    QCOMPARE(busy.two.owner, 7u);
    QCOMPARE(busy.three.tx.size(), std::size_t(0));
    cancel = true;
    Bus cancelledBus(before_, after_, cancel);
    QVERIFY_EXCEPTION_THROWN(find_repository_target(cancelledBus, cancel, {before_}),
                             std::runtime_error);
    QVERIFY(cancelledBus.requests.empty());
}

void RepositoryTargetTest::writeConfirmationMustMatchTargetNodeAndFileCount() {
    for (const auto &node : {QString("2"), QString("3")}) {
        const auto text = "TARGET_VERIFIED node=" + node +
                          " files=2\nRELEASE_VERIFIED node=" + node +
                          " owner_status=0\nCOMPLETE write verified_files=2 node=" + node + "\n";
        QVERIFY(rnet::qt::verified_controller_write(text));
        auto wrong = text;
        wrong.replace("RELEASE_VERIFIED node=" + node, "RELEASE_VERIFIED node=1");
        QVERIFY(!rnet::qt::verified_controller_write(wrong));
        wrong = text;
        wrong.replace("verified_files=2", "verified_files=1");
        QVERIFY(!rnet::qt::verified_controller_write(wrong));
        QVERIFY(!rnet::qt::verified_controller_write(text + "TARGET_VERIFIED node=2 files=2\n"));
    }
    QVERIFY(!rnet::qt::verified_controller_write(
        "RELEASE_VERIFIED node=2 owner_status=0\nCOMPLETE write verified_files=1\n"));
}
