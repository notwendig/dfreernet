/**
 * @file LabelsTest.cpp
 * @brief Labels test.
 */
#include "LabelsTest.h"
#include "functions.h"

void LabelsTest::cjsmSoftkeysKeepModeIndicesTimingAndDisableFlags() {
    rnet::ParameterCatalog catalog;
    std::vector<rnet::DocumentValue> values;
    auto add = [&](unsigned id, const char16_t *name, int number, unsigned mode = 0) {
        catalog.parameters[id].texts[1] = name;
        rnet::DocumentValue v;
        v.numeric = true;
        v.parameter = id;
        v.number = number;
        v.element = mode;
        values.push_back(v);
    };
    add(3036, u"SHORTCUT_KEY_TIMED_FUNCTION_TIME", 15);
    add(2547, u"DISABLE_SHORTCUT_2_KEY", 1);
    add(2538, u"SPEED_STEP_SIZE", 10);
    add(3037, u"SHORTCUT_KEY_1_FUNCTION", 62, 0);
    add(3038, u"SHORTCUT_KEY_1_TIMED_FUNCTION", 64, 0);
    add(3037, u"SHORTCUT_KEY_1_FUNCTION", 59, 1);
    add(3038, u"SHORTCUT_KEY_1_TIMED_FUNCTION", 13, 1);
    catalog.parameters[3487].texts[1] = u"FN_ICON_62";
    catalog.parameters[3487].texts[2] = u"Hazards";
    const auto keys = rnet::configuration_labels(values, catalog).value("softkeys").toObject();
    QCOMPARE(keys.value("hold_ms").toInt(), 1500);
    QCOMPARE(keys.value("speed_step").toInt(), 10);
    QCOMPARE(keys.value("disabled").toArray(), QJsonArray({false, true, false, false}));
    const auto modes = keys.value("modes").toObject();
    QCOMPARE(modes.value("0").toArray()[0].toObject(), QJsonObject({{"short", 62}, {"long", 64}}));
    QCOMPARE(modes.value("1").toArray()[0].toObject(), QJsonObject({{"short", 59}, {"long", 13}}));
    QCOMPARE(modes.value("0").toArray()[1].toObject(),
             QJsonObject({{"short", 255}, {"long", 255}}));
    QCOMPARE(keys.value("function_names").toObject().value("62").toString(), QString("Hazards"));
    values[0].number = 2;
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels(values, catalog), std::runtime_error);
}

void LabelsTest::icsIconOrderControlsAvailabilityWithoutInventingPictures() {
    rnet::ParameterCatalog catalog;
    const char16_t *names[] = {u"ICS_ELEVATOR",  u"ICS_RECLINE",         u"ICS_TILT",
                               u"ICS_LEGREST",   u"ICS_REC_MEM_1",       u"ICS_REC_MEM_2",
                               u"ICS_REC_MEM_3", u"ICS_STAND_A_AXIS_11", u"ICS_STAND_B_AXIS_12",
                               u"ICS_AXIS_14",   u"ICS_AXIS_15",         u"ICS_AXIS_16",
                               u"ICS_AXIS_13",   u"ICS_SAV_MEM_1"};
    const unsigned codes[] = {32, 33, 34, 35, 36, 37, 38, 42, 43, 45, 46, 47, 44, 39};
    std::vector<rnet::DocumentValue> values;
    for (unsigned i = 0; i < 14; ++i) {
        catalog.parameters[4000 + i].texts[1] = names[i];
        rnet::DocumentValue v;
        v.parameter = 4000 + i;
        v.numeric = true;
        v.number = i == 12 ? 0 : 1;
        values.push_back(v);
    }
    catalog.parameters[53].texts[1] = u"AXIS_DISPLAY";
    catalog.parameters[52].texts[1] = u"AXIS_CHANNEL";
    auto unrelated = values.front();
    unrelated.parameter = 53;
    unrelated.number = 1;
    values.push_back(unrelated);
    unrelated.parameter = 52;
    unrelated.number = 0;
    values.push_back(unrelated);
    const auto labels = rnet::configuration_labels(values, catalog);
    QCOMPARE(labels.value("seating_family").toString(), QString("ics"));
    QVERIFY(labels.value("axis_displays").toObject().isEmpty());
    for (unsigned i = 0; i < 14; ++i) {
        QCOMPARE(
            labels.value("ics_icon_order").toObject().value(QString::number(codes[i])).toInt(-1),
            i == 12 ? 0 : 1);
        QCOMPARE(labels.value("axis_enabled").toObject().value(QString::number(codes[i])).toBool(),
                 i != 12);
    }
    QCOMPARE(labels.value("axis_enabled").toObject().value("32").toBool(), true);
    auto off = values.front();
    off.number = 0;
    QVERIFY(!rnet::configuration_labels({off}, catalog)
                 .value("axis_enabled")
                 .toObject()
                 .value("32")
                 .toBool());
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({values.front(), off}, catalog),
                             std::runtime_error);
    off.number = 17;
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({off}, catalog), std::runtime_error);
}

void LabelsTest::icsAvailableFunctionsExcludeMissingAndManualAxesDespiteIconOrder() {
    rnet::ParameterCatalog catalog;
    catalog.parameters[2020].texts[1] = u"ICS_ELEVATOR";
    catalog.parameters[2022].texts[1] = u"ICS_RECLINE";
    catalog.parameters[2033].texts[1] = u"ICS_AXIS_14";
    catalog.parameters[2016].texts[1] = u"ICS_ELEVATOR_TYPE";
    catalog.parameters[2017].texts[1] = u"ICS_RECLINE_TYPE";
    catalog.parameters[2113].texts[1] = u"ICS_OPT2_TYPE";
    std::vector<rnet::DocumentValue> values;
    auto add = [&](unsigned id, int number) {
        rnet::DocumentValue v;
        v.parameter = id;
        v.numeric = true;
        v.number = number;
        values.push_back(v);
    };
    add(2020, 3);
    add(2022, 1);
    add(2033, 5);
    add(2016, 0);
    add(2017, 1);
    add(2113, 3);
    const auto labels = rnet::configuration_labels(values, catalog);
    QCOMPARE(labels.value("axis_enabled").toObject(),
             QJsonObject({{"32", false}, {"33", false}, {"45", true}}));
    QCOMPARE(labels.value("ics_function_types").toObject(),
             QJsonObject({{"32", 0}, {"33", 1}, {"45", 3}}));
    QCOMPARE(labels.value("ics_icon_order").toObject().value("32").toInt(), 3);
}

void LabelsTest::seatGraphicMasksUseOneFamilyAndPreserveZero() {
    rnet::ParameterCatalog catalog;
    catalog.parameters[53].texts[1] = u"AXIS_DISPLAY";
    catalog.parameters[1445].texts[1] = u"SM_AXIS_DISPLAY";
    catalog.parameters[2127].texts[1] = u"CXSM_AXIS_DISPLAY";
    rnet::DocumentValue a;
    a.parameter = 53;
    a.numeric = true;
    a.number = 31;
    auto zero = a;
    zero.element = 1;
    zero.number = 0;
    auto sm = a;
    sm.parameter = 1445;
    sm.number = 4;
    auto cx = sm;
    cx.parameter = 2127;
    cx.number = 61;
    auto labels = rnet::configuration_labels({a, zero, sm, cx}, catalog);
    QCOMPARE(labels.value("schema").toInt(), 2);
    QCOMPARE(labels.value("axis_displays").toObject(), QJsonObject({{"32", 31}, {"33", 0}}));
    QCOMPARE(rnet::configuration_labels({zero, sm, cx}, catalog).value("axis_displays").toObject(),
             QJsonObject({{"33", 0}}));
    QCOMPARE(rnet::configuration_labels({sm, cx}, catalog).value("axis_displays").toObject(),
             QJsonObject({{"32", 4}}));
    QCOMPARE(rnet::configuration_labels({cx}, catalog).value("axis_displays").toObject(),
             QJsonObject({{"32", 61}}));
    auto conflict = a;
    conflict.number = 1;
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({a, conflict}, catalog),
                             std::runtime_error);
    a.number = 64;
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({a}, catalog), std::runtime_error);
    a.number = -1;
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({a}, catalog), std::runtime_error);
}

void LabelsTest::activeSeatConfigurationIsSeparateFromPictureMasks() {
    rnet::ParameterCatalog catalog;
    catalog.parameters[52].texts[1] = u"AXIS_CHANNEL";
    catalog.parameters[53].texts[1] = u"AXIS_DISPLAY";
    catalog.parameters[950].texts[1] = u"AXIS_ACTIVE";
    catalog.parameters[1437].texts[1] = u"SM_AXIS_ENABLED";
    catalog.parameters[1445].texts[1] = u"SM_AXIS_DISPLAY";
    catalog.parameters[2126].texts[1] = u"CXSM_AXIS_CHANNEL";
    catalog.parameters[2127].texts[1] = u"CXSM_AXIS_DISPLAY";
    for (const auto &ids : {std::pair<unsigned, unsigned>{52, 53}, {1437, 1445}, {2126, 2127}}) {
        rnet::DocumentValue enable;
        enable.numeric = true;
        enable.parameter = ids.first;
        enable.number = 1;
        auto disabled = enable;
        disabled.element = 1;
        disabled.number = 0;
        auto display = enable;
        display.parameter = ids.second;
        display.number = 31;
        auto unused = enable;
        unused.parameter = 950;
        unused.number = 0;
        auto labels = rnet::configuration_labels({enable, disabled, display, unused}, catalog);
        QCOMPARE(labels.value("axis_enabled").toObject(),
                 QJsonObject({{"32", true}, {"33", false}}));
        QCOMPARE(labels.value("axis_displays").toObject(), QJsonObject({{"32", 31}}));
        auto conflict = enable;
        conflict.number = 0;
        QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({enable, conflict, display}, catalog),
                                 std::runtime_error);
        enable.number = 256;
        QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({enable, display}, catalog),
                                 std::runtime_error);
    }
}

void LabelsTest::configuredNamesUseTheirActualInstanceIndices() {
    rnet::ParameterCatalog catalog;
    catalog.parameters[1].texts[1] = u"MODE_NAME";
    catalog.parameters[2].texts[1] = u"PROFILE_NAME";
    catalog.parameters[3].texts[1] = u"AXIS_NAME";
    std::vector<rnet::DocumentValue> values;
    auto add = [&](unsigned parameter, unsigned group, unsigned profile, unsigned element,
                   const std::u16string &name) {
        rnet::DocumentValue v;
        v.parameter = parameter;
        v.group = group;
        v.profile = profile;
        v.element = element;
        v.text = name;
        values.push_back(v);
    };
    add(1, 0, 0, 1, u"  Demo Sitzmodus  ");
    add(2, 1, 7, 0, u"Escort & Guest");
    add(3, 0, 0, 4, u"Position Ä");
    add(1, 0, 0, 8, u"Outside mode range");
    add(3, 0, 0, 16, u"Outside axis range");
    add(3, 0, 0, 2, u"   ");
    auto labels = rnet::configuration_labels(values, catalog);
    QCOMPARE(labels.value("modes").toObject(), QJsonObject({{"1", "Demo Sitzmodus"}}));
    QCOMPARE(labels.value("profiles").toObject(), QJsonObject({{"7", "Escort & Guest"}}));
    QCOMPARE(labels.value("axes").toObject(),
             QJsonObject({{"36", QString::fromUtf8("Position Ä")}}));
}

void LabelsTest::duplicateConflictDoesNotSelectAnArbitraryName() {
    rnet::ParameterCatalog catalog;
    catalog.parameters[1].texts[1] = u"MODE_NAME";
    rnet::DocumentValue a;
    a.parameter = 1;
    a.text = u"A";
    auto b = a;
    b.text = u"B";
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({a, b}, catalog), std::runtime_error);
    b.text = std::u16string(97, u'x');
    QVERIFY_EXCEPTION_THROWN(rnet::configuration_labels({b}, catalog), std::runtime_error);
}

void LabelsTest::readOnlyPolicyNeverPermitsControllerWrites() {
    auto allowed = [](unsigned id, std::initializer_list<std::uint8_t> bytes) {
        return rnet::repository_read_allowed(id, bytes.begin(), bytes.size());
    };
    QVERIFY(allowed(0x78f, {0x42, 0x80, 0, 0, 0, 0, 0, 0}));
    QVERIFY(allowed(0x78f, {0x22, 0x80, 0, 0, 0x1f, 0, 0, 0}));
    QVERIFY(allowed(0x78f, {0x22, 0x80, 0, 0, 0, 0, 0, 0}));
    QVERIFY(allowed(0x1e3f0001, {}));
    QVERIFY(!allowed(0x02000000, {100, 100}));
    QVERIFY(!allowed(0x00c, {}));
    QVERIFY(!allowed(0x002, {}));
    QVERIFY(!allowed(0x78f, {0x22, 0x84, 0, 0, 1, 0, 0, 0}));
    QVERIFY(!allowed(0x78f, {0x12, 0x8c, 0, 0, 16, 0, 0, 0}));
    QVERIFY(!allowed(0x78f, {0x22, 0x82, 0, 0, 16, 0, 0, 0}));
}
