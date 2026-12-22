/**
 * @file ConfigurationTest.cpp
 * @brief Configuration test.
 */
#include "ConfigurationTest.h"
#include "functions.h"

QString ConfigurationTest::helper(QTemporaryDir &directory, const QByteArray &body) {
    auto path = directory.filePath("reader.py");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write("#!/usr/bin/python3\nimport sys,os,json,signal,time\n");
    file.write(body);
    file.close();
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    return path;
}

QByteArray ConfigurationTest::labelsScript() {
    return "os.mkdir(sys.argv[2])\nlabels={'schema':1,'modes':{'0':'Demo Drive','1':'Demo "
           "Seat'},'profiles':{'7':'Demo Escort'},'axes':{'32':'Demo Lift','36':'Demo "
           "Memory'}}\njson.dump(labels,open(os.path.join(sys.argv[2],'configuration-labels.json'),"
           "'w'))\n";
}

void ConfigurationTest::softkeyMetadataIsValidatedAtomically() {
    AttendantController demo;
    QJsonObject good{{"schema", 2},
                     {"modes", QJsonObject()},
                     {"profiles", QJsonObject()},
                     {"axes", QJsonObject()},
                     {"axis_displays", QJsonObject()},
                     {"softkeys", demo.softkeyConfiguration()}};
    ConfiguredNames names;
    QVERIFY(names.load(good));
    const auto saved = names.softkeys();
    for (const auto &field :
         {QString("hold_ms"), QString("speed_step"), QString("disabled"), QString("modes")}) {
        auto bad = good;
        auto keys = bad["softkeys"].toObject();
        keys[field] = QString("invalid");
        bad["softkeys"] = keys;
        QVERIFY(!names.load(bad));
        QCOMPARE(names.softkeys(), saved);
    }
    auto bad = good;
    auto keys = bad["softkeys"].toObject();
    auto modes = keys["modes"].toObject();
    auto bindings = modes["0"].toArray();
    bindings[0] = QJsonObject{{"short", 256}, {"long", 255}};
    modes["0"] = bindings;
    keys["modes"] = modes;
    bad["softkeys"] = keys;
    QVERIFY(!names.load(bad));
    QCOMPARE(names.softkeys(), saved);
}

void ConfigurationTest::cachedNamesNeverBypassStartupReadOrModuleReadiness() {
    QTemporaryDir directory;
    QVERIFY(QDir().mkpath(directory.filePath("cache")));
    const QJsonObject labels{{"schema", 1},
                             {"modes", QJsonObject{{"0", "Cached Drive"}}},
                             {"profiles", QJsonObject{{"7", "Cached Escort"}}},
                             {"axes", QJsonObject()}};
    QFile cache(directory.filePath("cache/labels.json"));
    QVERIFY(cache.open(QIODevice::WriteOnly));
    cache.write(QJsonDocument(QJsonObject{{"fingerprint", "a"}, {"labels", labels}}).toJson());
    cache.close();
    const auto path =
        helper(directory,
               "open(os.path.join(os.path.dirname(__file__),'unexpected-start'),'w').close()\n");
    AttendantController controller;
    controller.setCanInterface("offline-test-interface-too-long");
    controller.configureStartupRead(path, directory.filePath("cache"), "a");
    QCOMPARE(controller.configuredModeName(), QString("Cached Drive"));
    controller.allowCanTx(true);
    controller.registerOnDataFrame();
    QTest::qWait(100);
    QVERIFY(!controller.controlsEnabled());
    QVERIFY(!controller.attendantControl());
    QCOMPARE(controller.canTxCount(), QString("0"));
    QVERIFY(!QFile::exists(directory.filePath("unexpected-start")));
    controller.systemPowerOffRequested();
    QVERIFY(!controller.controlsEnabled());
}

void ConfigurationTest::loadsFreshLabelsAndOnlyMatchingCachedProfile() {
    QTemporaryDir directory;
    auto path = helper(
        directory,
        labelsScript() +
            "print('TX 78F#4080000000000000',flush=True)\nassert sys.stdin.readline().strip()=='RX "
            "790#2f80000000000000'\nprint('RELEASE_VERIFIED node=2 "
            "owner_status=0')\nprint('COMPLETE mode=read files=1 errors=0 cancelled=0 "
            "candidate_selectors=1',flush=True)\n");
    ConfigurationRead reader;
    QSignalSpy names(&reader, &ConfigurationRead::namesAvailable),
        errors(&reader, &ConfigurationRead::failed);
    reader.configure(path, directory.filePath("cache"), "profile-a");
    connect(&reader, &ConfigurationRead::requestFrame, &reader,
            [&](quint32 id, const QByteArray &data) {
                QCOMPARE(id, quint32(0x78f));
                QCOMPARE(data, QByteArray::fromHex("4080000000000000"));
                reader.receive(0x790, QByteArray::fromHex("2f80000000000000"));
            });
    reader.start();
    QTRY_COMPARE_WITH_TIMEOUT(names.size(), 1, 5000);
    QCOMPARE(errors.size(), 0);
    QVERIFY(!reader.active());
    QVERIFY(names[0][1].toBool());
    ConfiguredNames configured;
    QVERIFY(configured.load(names[0][0].toJsonObject()));
    QCOMPARE(configured.mode(2), QString("Demo Seat"));
    QCOMPARE(configured.profile(8), QString("Demo Escort"));
    QCOMPARE(configured.axis(0x24), QString("Demo Memory"));
    ConfigurationRead same;
    QSignalSpy cached(&same, &ConfigurationRead::namesAvailable);
    same.configure(path, directory.filePath("cache"), "profile-a");
    QCOMPARE(cached.size(), 1);
    QVERIFY(!cached[0][1].toBool());
    ConfigurationRead different;
    QSignalSpy other(&different, &ConfigurationRead::namesAvailable);
    different.configure(path, directory.filePath("cache"), "profile-b");
    QCOMPARE(other.size(), 0);
}

void ConfigurationTest::writeRequestIsRejectedBeforeAnyFrameIsForwarded() {
    QTemporaryDir directory;
    auto path = helper(directory, "print('TX 02000000#6464',flush=True)\ntime.sleep(2)\n");
    ConfigurationRead reader;
    QSignalSpy requests(&reader, &ConfigurationRead::requestFrame),
        errors(&reader, &ConfigurationRead::failed);
    reader.configure(path, directory.filePath("cache"), "a");
    reader.start();
    QTRY_COMPARE_WITH_TIMEOUT(errors.size(), 1, 5000);
    QCOMPARE(requests.size(), 0);
    QVERIFY(!reader.active());
}

void ConfigurationTest::incompleteReadCannotPublishNames() {
    QTemporaryDir directory;
    auto path =
        helper(directory, labelsScript() + "print('COMPLETE mode=read files=1 errors=0 cancelled=0 "
                                           "candidate_selectors=1',flush=True)\n");
    ConfigurationRead reader;
    QSignalSpy names(&reader, &ConfigurationRead::namesAvailable),
        errors(&reader, &ConfigurationRead::failed);
    reader.configure(path, directory.filePath("cache"), "a");
    reader.start();
    QTRY_COMPARE_WITH_TIMEOUT(errors.size(), 1, 5000);
    QCOMPARE(names.size(), 0);
    QVERIFY(!QFile::exists(directory.filePath("cache/labels.json")));
}

void ConfigurationTest::normalCancellationOnlyForwardsRelease() {
    QTemporaryDir directory;
    auto path =
        helper(directory, "def stop(*args):\n print('TX 78F#2381000001000000',flush=True)\n "
                          "print('TX 78F#2380000000000000',flush=True)\n "
                          "sys.exit(2)\nsignal.signal(signal.SIGTERM,stop)\nprint('TX "
                          "78F#4380000000000000',flush=True)\nwhile True: time.sleep(.1)\n");
    ConfigurationRead reader;
    QSignalSpy requests(&reader, &ConfigurationRead::requestFrame),
        errors(&reader, &ConfigurationRead::failed);
    reader.configure(path, directory.filePath("cache"), "a");
    connect(&reader, &ConfigurationRead::requestFrame, &reader, [&](quint32, const QByteArray &) {
        if (requests.size() == 1)
            QTimer::singleShot(0, &reader, [&] { reader.cancel(true); });
    });
    reader.start();
    QTRY_VERIFY_WITH_TIMEOUT(!reader.active(), 5000);
    QCOMPARE(errors.size(), 0);
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests[1][1].toByteArray(), QByteArray::fromHex("2380000000000000"));
}

void ConfigurationTest::powerOffCancellationDropsAlreadyQueuedRequests() {
    QTemporaryDir directory;
    auto path = helper(directory, "print('TX 78F#4380000000000000',flush=True)\nprint('TX "
                                  "78F#2380000000000000',flush=True)\ntime.sleep(2)\n");
    ConfigurationRead reader;
    QSignalSpy requests(&reader, &ConfigurationRead::requestFrame);
    reader.configure(path, directory.filePath("cache"), "a");
    connect(&reader, &ConfigurationRead::requestFrame, &reader,
            [&](quint32, const QByteArray &) { reader.cancel(false); });
    reader.start();
    QTRY_VERIFY_WITH_TIMEOUT(!reader.active(), 5000);
    QCOMPARE(requests.size(), 1);
    QVERIFY(!reader.permitsRequests());
}

void ConfigurationTest::invalidNameMapIsAtomicAndKeepsUserText() {
    ConfiguredNames names;
    QJsonObject good{{"schema", 1},
                     {"modes", QJsonObject{{"1", "Name & %1"}}},
                     {"profiles", QJsonObject()},
                     {"axes", QJsonObject{{"32", QString::fromUtf8("Rücken Ä")}}}};
    QVERIFY(names.load(good));
    QCOMPARE(names.mode(2), QString("Name & %1"));
    auto bad = good;
    bad["axes"] = QJsonObject{{"48", "Outside seating family"}};
    QVERIFY(!names.load(bad));
    QCOMPARE(names.mode(2), QString("Name & %1"));
    QCOMPARE(names.axis(0x20), QString::fromUtf8("Rücken Ä"));
}

void ConfigurationTest::seatDisplayMapIsValidatedAtomically() {
    ConfiguredNames names;
    QJsonObject good{{"schema", 2},
                     {"modes", QJsonObject()},
                     {"profiles", QJsonObject()},
                     {"axes", QJsonObject()},
                     {"axis_displays", QJsonObject{{"32", 31}, {"47", 0}}}};
    QVERIFY(names.load(good));
    const auto expected = names.axisDisplays();
    for (const auto &badMap :
         {QJsonObject{{"32", 64}}, QJsonObject{{"32", -1}}, QJsonObject{{"32", 1.5}},
          QJsonObject{{"32", true}}, QJsonObject{{"32", "31"}}, QJsonObject{{"032", 31}},
          QJsonObject{{"48", 31}}}) {
        auto bad = good;
        bad["axis_displays"] = badMap;
        QVERIFY(!names.load(bad));
        QCOMPARE(names.axisDisplays(), expected);
    }
    auto bad = good;
    bad.remove("axis_displays");
    QVERIFY(!names.load(bad));
    bad["schema"] = 1;
    QVERIFY(names.load(bad));
    QVERIFY(names.axisDisplays().isEmpty());
}

void ConfigurationTest::explicitAxisAssignmentsExcludeDisabledAndUnspecifiedAxes() {
    ConfiguredNames names;
    QJsonObject labels{{"schema", 2},
                       {"modes", QJsonObject()},
                       {"profiles", QJsonObject()},
                       {"axes", QJsonObject()},
                       {"axis_displays", QJsonObject{{"32", 31}, {"33", 61}, {"34", 16}}},
                       {"axis_enabled", QJsonObject{{"32", true}, {"33", false}}}};
    QVERIFY(names.load(labels));
    QCOMPARE(names.axisDisplays(), QJsonObject({{"32", 31}, {"33", 0}, {"34", 0}}));
    for (const auto &invalid :
         {QJsonObject{{"32", 1}}, QJsonObject{{"48", true}}, QJsonObject{{"032", true}}}) {
        auto bad = labels;
        bad["axis_enabled"] = invalid;
        QVERIFY(!names.load(bad));
        QCOMPARE(names.axisDisplays().value("32").toInt(), 31);
    }
}

void ConfigurationTest::icsUsesActualOrderIncludingPreviouslyUnknownFunctionSlots() {
    ConfiguredNames names;
    QJsonObject labels{{"schema", 2},
                       {"modes", QJsonObject()},
                       {"profiles", QJsonObject()},
                       {"axes", QJsonObject()},
                       {"seating_family", "ics"},
                       {"axis_displays", QJsonObject{{"32", 31}}},
                       {"ics_icon_order", QJsonObject{{"32", 0}, {"44", 2}, {"39", 6}}}};
    QVERIFY(names.load(labels));
    QVERIFY(names.ics());
    QVERIFY(names.axisDisplays().isEmpty());
    QCOMPARE(names.availability(), QJsonObject({{"32", false}, {"44", true}, {"39", true}}));
    QCOMPARE(names.iconOrder().value("44").toInt(), 2);
    auto bad = labels;
    bad["ics_icon_order"] = QJsonObject{{"44", 17}};
    QVERIFY(!names.load(bad));
    bad["ics_icon_order"] = QJsonObject{{"44", true}};
    QVERIFY(!names.load(bad));
    labels["axis_enabled"] = QJsonObject{{"32", false}, {"44", false}, {"39", true}};
    QVERIFY(names.load(labels));
    QVERIFY(!names.availability().value("44").toBool());
    QVERIFY(names.availability().value("39").toBool());
}
