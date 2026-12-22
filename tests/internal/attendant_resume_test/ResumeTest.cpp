/**
 * @file ResumeTest.cpp
 * @brief Resume test.
 */
#include "ResumeTest.h"
#include "functions.h"

QJsonObject ResumeTest::profile() {
    return {{"identities", QJsonArray{"1122334455667788", "0100000000000000", "0200000000000000",
                                      "0300000000000000", "0400000000000000"}},
            {"resume_reference", QJsonObject{{"configuration", QJsonArray{"01000000", "02000000"}},
                                             {"flags", "12345678"},
                                             {"profiles", "80000000"}}}};
}

QStringList ResumeTest::fingerprint(RegisteredResume &r) {
    r.begin(0);
    r.receive(0x00e, QByteArray::fromHex("0100000000000000"), 0);
    r.receive(0x03c30f0f, QByteArray(7, char(0x87)), 10);
    r.receive(0x00e, QByteArray::fromHex("0100000000000000"), 20);
    return r.receive(0x03c30f0f, QByteArray(7, char(0x87)), 30);
}

QStringList ResumeTest::identities(RegisteredResume &r) {
    QStringList frames;
    for (int node = 1; node <= 4; ++node) {
        QByteArray identity(8, 0);
        identity[0] = char(node);
        for (int part = 0; part < 2; ++part) {
            QByteArray reply = QByteArray::fromHex(part ? "2fc90000" : "2fc80000");
            reply += identity.mid(part * 4, 4);
            frames += r.receive(0x790 + node, reply, 40 + node * 4 + part);
        }
    }
    return frames;
}

QStringList ResumeTest::configuration(RegisteredResume &r) {
    QStringList frames;
    int time = 100;
    for (const auto *value :
         {"4080000000000000", "2080000010000000", "4081000000000000", "208f000001000000",
          "4081000000000000", "208f000002000000", "4080000000000000"})
        frames += r.receive(0x793, QByteArray::fromHex(value), time++);
    return frames;
}

void ResumeTest::verifiedExistingAssignmentActivatesWithoutRegistrationOrTakeover() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    QVERIFY(r.configured());
    auto frames = fingerprint(r);
    QCOMPARE(frames, QStringList{"78f#41c8000000000000"});
    frames += identities(r);
    QCOMPARE(r.state(), RegisteredResume::State::Configuration);
    frames += configuration(r);
    QCOMPARE(r.state(), RegisteredResume::State::Flags);
    frames += r.receive(0x793, QByteArray::fromHex("2040000012345678"), 200);
    QCOMPARE(r.state(), RegisteredResume::State::Profiles);
    frames += r.receive(0x793, QByteArray::fromHex("2050000080000000"), 201);
    QVERIFY(r.ready());
    QVERIFY(r.error().isEmpty());
    QCOMPARE(frames.size(), 17);
    for (const auto &frame : frames) {
        QVERIFY(frame.startsWith("780#") ||
                frame.startsWith("78f#")); // only POP, no discovery or motion
        const auto body = QByteArray::fromHex(frame.mid(4).toLatin1());
        QVERIFY((quint8(body[0]) & 0xf0) == 0x40 || quint8(body[0]) == 0x23);
    }
    QVERIFY(r.tick(100000).isEmpty());
    QVERIFY(r.ready());
    r.reset();
    QVERIFY(!r.ready());
    QVERIFY(!r.started());
}

void ResumeTest::jsmEepromProvesRegistrationWhenOpaqueReadbacksChange() {
    for (int changed : {-1, 2, 3, 6, 14, 23}) {
        auto p = profile();
        p["announcement_keys"] = "0102030405060708";
        auto ref = p["resume_reference"].toObject();
        ref["verify_jsm_registration"] = true;
        ref["configuration"] = QJsonArray{"99000000", "88000000"};
        p["resume_reference"] = ref;
        RegisteredResume r;
        QVERIFY(r.configure(p));
        fingerprint(r);
        identities(r);
        configuration(r);
        QCOMPARE(r.state(), RegisteredResume::State::Flags);
        r.receive(0x793, QByteArray::fromHex("2040000012345678"), 200);
        QCOMPARE(r.receive(0x793, QByteArray::fromHex("2050000080000000"), 201),
                 QStringList{"78f#41c7000000000000"});
        QVERIFY(!r.ready());
        QCOMPARE(r.receive(0x791, QByteArray::fromHex("2fc7000002000000"), 210),
                 QStringList{"78f#21000100a8010000"});
        QByteArray region(28, 0);
        region[2] = 1;
        region[3] = 5;
        region[6] = 3;
        region[23] = 2;
        region.replace(14, 8, QByteArray::fromHex("0102030405060708"));
        if (changed >= 0)
            region[changed] ^= 1;
        for (int i = 0; i < 7; ++i) {
            QCOMPARE(r.state(), RegisteredResume::State::EepromLocation);
            QCOMPARE(r.receive(0x791, QByteArray::fromHex("4f00010000000000"), 220 + i * 2),
                     QStringList{"78f#4104010000000000"});
            const auto frames = r.receive(
                0x791, QByteArray::fromHex("2f040100") + region.mid(i * 4, 4), 221 + i * 2);
            if (i < 6)
                QCOMPARE(frames.size(), 1);
        }
        QCOMPARE(r.ready(), changed < 0);
        if (changed >= 0)
            QCOMPARE(r.state(), RegisteredResume::State::Failed);
    }
}

void ResumeTest::jsmReadIsOptInAndRejectsOtherProgrammersOrWrongTargets() {
    auto p = profile();
    auto ref = p["resume_reference"].toObject();
    ref["verify_jsm_registration"] = true;
    p["resume_reference"] = ref;
    RegisteredResume r;
    QVERIFY(!r.configure(p));
    p["announcement_keys"] = "0102030405060708";
    QVERIFY(r.configure(p));
    fingerprint(r);
    r.receive(0x78f, QByteArray::fromHex("41c8000000000000"), 40);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    for (const auto &product :
         {QByteArray::fromHex("2fc7000001000000"), QByteArray::fromHex("cfc7000000000000")}) {
        QVERIFY(r.configure(p));
        fingerprint(r);
        identities(r);
        configuration(r);
        r.receive(0x793, QByteArray::fromHex("2040000012345678"), 200);
        r.receive(0x793, QByteArray::fromHex("2050000080000000"), 201);
        QVERIFY(r.receive(0x792, product, 210).isEmpty());
        QCOMPARE(r.state(), RegisteredResume::State::JsmProduct);
        r.receive(0x791, product, 211);
        QCOMPARE(r.state(), RegisteredResume::State::Failed);
    }
    QVERIFY(r.configure(p));
    fingerprint(r);
    identities(r);
    configuration(r);
    r.receive(0x793, QByteArray::fromHex("2040000012345678"), 200);
    r.receive(0x793, QByteArray::fromHex("2050000080000000"), 201);
    r.receive(0x791, QByteArray::fromHex("2fc7000002000000"), 210);
    QVERIFY(r.receive(0x791, QByteArray::fromHex("2f00010000000000"), 211)
                .isEmpty()); // Cursor needs 4F.
    r.tick(710);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(!r.ready());
}

void ResumeTest::fingerprintMustMatchAndRepeat() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    r.begin(0);
    QVERIFY(r.receive(0x00e, QByteArray::fromHex("9900000000000000"), 10).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(!r.ready());
    r.reset();
    r.begin(0);
    r.receive(0x00e, QByteArray::fromHex("0100000000000000"), 0);
    QVERIFY(r.receive(0x03c30f0f, QByteArray(7, char(0x87)), 10).isEmpty());
    QVERIFY(r.tick(1500).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(r.receive(0x00e, QByteArray::fromHex("0100000000000000"), 1600).isEmpty());
}

void ResumeTest::registeredNodeIdentityMustMatch() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    fingerprint(r);
    QVERIFY(r.receive(0x791, QByteArray::fromHex("2fc8000099000000"), 40).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(r.tick(10000).isEmpty()); // one attempt, no retry or registration fallback
}

void ResumeTest::otherClientsAndPartialRepliesCannotAdvance() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    fingerprint(r);
    QVERIFY(r.receive(0x791, QByteArray::fromHex("20c8000001000000"), 40).isEmpty());
    QVERIFY(r.receive(0x792, QByteArray::fromHex("2fc8000001000000"), 41).isEmpty());
    QVERIFY(r.receive(0x791, QByteArray::fromHex("2fc80000010000"), 42).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Identities);
    r.tick(530);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
}

void ResumeTest::conflictingSlotZeroStopsBeforeActivation() {
    for (quint32 id : {0x780u, 0x02000000u, 0x040u, 0x1fb00000u}) {
        RegisteredResume r;
        QVERIFY(r.configure(profile()));
        fingerprint(r);
        QVERIFY(r.receive(id, QByteArray(8, 0), 40).isEmpty());
        QCOMPARE(r.state(), RegisteredResume::State::Failed);
    }
}

void ResumeTest::configTimeoutAndCancellationReleaseOnlyOurReadSession() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    fingerprint(r);
    identities(r);
    QCOMPARE(r.tick(1100), QStringList{"780#2380000000000000"});
    QVERIFY(r.tick(2000).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    r.reset();
    fingerprint(r);
    identities(r);
    QCOMPARE(r.cancel(), QStringList{"780#2380000000000000"});
    QVERIFY(r.cancel().isEmpty());
    QVERIFY(!r.started());
    QVERIFY(!r.ready());
}

void ResumeTest::rejectedOpenDoesNotReleaseAnotherSession() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    fingerprint(r);
    identities(r);
    QVERIFY(r.receive(0x793, QByteArray::fromHex("c080000000000000"), 100).isEmpty());
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(r.tick(2000).isEmpty());
}

void ResumeTest::changedConfigurationAndAssignmentsAreRejected() {
    RegisteredResume r;
    QVERIFY(r.configure(profile()));
    fingerprint(r);
    identities(r);
    configuration(r);
    r.receive(0x793, QByteArray::fromHex("2040000012345678"), 200);
    r.receive(0x793, QByteArray::fromHex("2050000001000000"), 201);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(!r.ready());
    auto p = profile();
    auto ref = p.value("resume_reference").toObject();
    ref["profiles"] = "01000000";
    p["resume_reference"] = ref;
    QVERIFY(!r.configure(p));
    QVERIFY(!r.configured());
    p = profile();
    ref = p.value("resume_reference").toObject();
    ref["flags"] = "zzzzzzzz";
    p["resume_reference"] = ref;
    QVERIFY(!r.configure(p));
    QVERIFY(!r.configured());
    QVERIFY(r.configure(QJsonObject{}));
    QVERIFY(!r.configured()); // backward compatible, power-on only
}

void ResumeTest::changedParameterSignatureOrFlagsCannotActivate() {
    auto p = profile();
    auto ref = p.value("resume_reference").toObject();
    ref["configuration"] = QJsonArray{"99000000", "02000000"};
    p["resume_reference"] = ref;
    RegisteredResume r;
    QVERIFY(r.configure(p));
    fingerprint(r);
    identities(r);
    const auto frames = configuration(r);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(!r.ready());
    QVERIFY(!frames.contains("780#4340000000000000"));
    r.configure(profile());
    fingerprint(r);
    identities(r);
    configuration(r);
    r.receive(0x793, QByteArray::fromHex("2040000099999999"), 200);
    QCOMPARE(r.state(), RegisteredResume::State::Failed);
    QVERIFY(!r.ready());
}
