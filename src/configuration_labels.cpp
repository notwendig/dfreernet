/**
 * @file configuration_labels.cpp
 * @brief Configuration labels operations.
 */
#include "configuration_labels.h"
#include <QJsonArray>
#include <QMap>
#include <QString>

namespace rnet {
QJsonObject configuration_labels(const std::vector<DocumentValue> &values,
                                 const ParameterCatalog &catalog) {
    QJsonObject modes, profiles, axes, displays[3], enabled[3], icsOrder, icsEnabled, icsTypes,
        softkeyModes, functionNames;
    QJsonArray disabled{false, false, false, false};
    int holdMs = 1000, speedStep = 20;
    QMap<QString, int> seenSoftkeys;

    /**
     * @brief Local aggregate holding ics axis.
     * @note This aggregate is local to its operation and has no independent interface.
     */
    struct IcsAxis {          /**
                               * @brief Name retained by this instance.
                               */
        const char16_t *name; /**
                               * @brief Code retained by this instance.
                               */
        unsigned code;
    };

    // Protocol identifiers only: availability and order come from the document.
    const IcsAxis icsAxes[] = {
        {u"ICS_ELEVATOR", 0x20},  {u"ICS_RECLINE", 0x21},         {u"ICS_TILT", 0x22},
        {u"ICS_LEGREST", 0x23},   {u"ICS_REC_MEM_1", 0x24},       {u"ICS_REC_MEM_2", 0x25},
        {u"ICS_REC_MEM_3", 0x26}, {u"ICS_SAV_MEM_1", 0x27},       {u"ICS_SAV_MEM_2", 0x28},
        {u"ICS_SAV_MEM_3", 0x29}, {u"ICS_STAND_A_AXIS_11", 0x2a}, {u"ICS_STAND_B_AXIS_12", 0x2b},
        {u"ICS_AXIS_13", 0x2c},   {u"ICS_AXIS_14", 0x2d},         {u"ICS_AXIS_15", 0x2e},
        {u"ICS_AXIS_16", 0x2f}};
    const IcsAxis icsTypeAxes[] = {{u"ICS_ELEVATOR_TYPE", 0x20}, {u"ICS_RECLINE_TYPE", 0x21},
                                   {u"ICS_TILT_TYPE", 0x22},     {u"ICS_LEGREST_TYPE", 0x23},
                                   {u"ICS_OPT1_TYPE", 0x2c},     {u"ICS_OPT2_TYPE", 0x2d},
                                   {u"ICS_OPT3_TYPE", 0x2e},     {u"ICS_OPT4_TYPE", 0x2f}};
    for (const auto &value : values) {
        const auto definition = catalog.parameters.find(value.parameter);
        if (definition == catalog.parameters.end())
            continue;
        const auto &name = definition->second.texts[1];
        if (value.numeric) {
            if (value.group == 0 && name == u"SHORTCUT_KEY_TIMED_FUNCTION_TIME") {
                if (value.number < 3 || value.number > 50)
                    throw std::runtime_error("Invalid softkey hold time");
                holdMs = int(value.number) * 100;
                continue;
            }
            if (value.group == 0 && name == u"SPEED_STEP_SIZE") {
                if (value.number < 1 || value.number > 80)
                    throw std::runtime_error("Invalid speed step size");
                speedStep = int(value.number);
                continue;
            }
            const auto symbol = QString::fromStdU16String(name);
            if (value.group == 0 && symbol.startsWith("DISABLE_SHORTCUT_") &&
                symbol.endsWith("_KEY")) {
                const int key = symbol.mid(17, 1).toInt() - 1;
                if (key >= 0 && key < 4) {
                    if (value.number < 0 || value.number > 1)
                        throw std::runtime_error("Invalid softkey disable flag");
                    disabled[key] = bool(value.number);
                    continue;
                }
            }
            if (value.group == 0 && value.element < 8 && symbol.startsWith("SHORTCUT_KEY_")) {
                const int key = symbol.mid(13, 1).toInt() - 1;
                const bool timed = symbol.endsWith("_TIMED_FUNCTION");
                if (key >= 0 && key < 4 && (timed || symbol.endsWith("_FUNCTION"))) {
                    if (value.number < 0 || value.number > 255)
                        throw std::runtime_error("Invalid softkey function");
                    const auto identity =
                        QString("%1/%2/%3").arg(value.element).arg(key).arg(timed);
                    if (seenSoftkeys.contains(identity) &&
                        seenSoftkeys.value(identity) != value.number)
                        throw std::runtime_error("Conflicting softkey function");
                    seenSoftkeys.insert(identity, int(value.number));
                    const auto mode = QString::number(value.element);
                    auto keys = softkeyModes.value(mode).toArray();
                    if (keys.isEmpty())
                        for (int n = 0; n < 4; ++n)
                            keys.append(QJsonObject{{"short", 255}, {"long", 255}});
                    auto binding = keys[key].toObject();
                    binding.insert(timed ? "long" : "short", int(value.number));
                    keys[key] = binding;
                    softkeyModes.insert(mode, keys);
                    continue;
                }
            }
            bool ics = false;
            if (value.group == 0)
                for (const auto &axis : icsTypeAxes)
                    if (name == axis.name) {
                        if (value.number < 0 || value.number > 7)
                            throw std::runtime_error(
                                "Unknown configured ICS available-function type");
                        const auto key = QString::number(axis.code);
                        if (icsTypes.contains(key) && icsTypes.value(key).toInt() != value.number)
                            throw std::runtime_error("Conflicting ICS available-function types");
                        icsTypes.insert(key, int(value.number));
                        ics = true;
                        break;
                    }
            if (ics)
                continue;
            if (value.group == 0)
                for (const auto &axis : icsAxes)
                    if (name == axis.name) {
                        if (value.number < 0 || value.number > 16)
                            throw std::runtime_error("Invalid configured ICS seat icon order");
                        const auto key = QString::number(axis.code);
                        if (icsOrder.contains(key) && icsOrder.value(key).toInt() != value.number)
                            throw std::runtime_error("Conflicting configured ICS seat icon order");
                        icsOrder.insert(key, int(value.number));
                        icsEnabled.insert(key, value.number != 0);
                        ics = true;
                        break;
                    }
            if (ics)
                continue;
            const int enableFamily = name == u"AXIS_CHANNEL"        ? 0
                                     : name == u"SM_AXIS_ENABLED"   ? 1
                                     : name == u"CXSM_AXIS_CHANNEL" ? 2
                                                                    : -1;
            if (enableFamily >= 0 && value.group == 0 && value.element < 16) {
                const int maximum = enableFamily == 0 ? 63 : enableFamily == 1 ? 1 : 255;
                if (value.number < 0 || value.number > maximum)
                    throw std::runtime_error("Invalid configured seat axis assignment");
                auto &map = enabled[enableFamily];
                const auto key = QString::number(0x20 + value.element);
                const bool active = value.number != 0;
                if (map.contains(key) && map.value(key).toBool() != active)
                    throw std::runtime_error("Conflicting configured seat axis assignments");
                map.insert(key, active);
                continue;
            }
            const int family = name == u"AXIS_DISPLAY"        ? 0
                               : name == u"SM_AXIS_DISPLAY"   ? 1
                               : name == u"CXSM_AXIS_DISPLAY" ? 2
                                                              : -1;
            if (family < 0 || value.group != 0 || value.element >= 16)
                continue;
            if (value.number < 0 || value.number > 63)
                throw std::runtime_error("Invalid configured seat graphic");
            auto &map = displays[family];
            const auto key = QString::number(0x20 + value.element);
            if (map.contains(key) && map.value(key).toInt() != value.number)
                throw std::runtime_error("Conflicting configured seat graphics");
            map.insert(key, int(value.number));
            continue;
        }
        QJsonObject *target = nullptr;
        unsigned index = 0;
        if (name == u"MODE_NAME" && value.group == 0 && value.element < 8) {
            target = &modes;
            index = value.element;
        } else if (name == u"PROFILE_NAME" && value.group == 1 && value.profile < 8) {
            target = &profiles;
            index = value.profile;
        } else if (name == u"AXIS_NAME" && value.group == 0 && value.element < 16) {
            target = &axes;
            index = 0x20 + value.element;
        }
        if (!target)
            continue;
        auto label = QString::fromStdU16String(value.text).simplified();
        if (label.isEmpty())
            continue;
        if (label.size() > 96)
            throw std::runtime_error("Configured display name exceeds supported length");
        const auto key = QString::number(index);
        if (target->contains(key) && target->value(key).toString() != label)
            throw std::runtime_error("Conflicting configured display names");
        target->insert(key, label);
    }
    for (const auto &[id, definition] : catalog.parameters) {
        Q_UNUSED(id);
        const auto symbol = QString::fromStdU16String(definition.texts[1]);
        if (!symbol.startsWith("FN_ICON_"))
            continue;
        bool ok = false;
        const int code = symbol.mid(8).toInt(&ok);
        if (ok && code >= 0 && code < 255)
            functionNames.insert(QString::number(code),
                                 QString::fromStdU16String(definition.name()));
    }
    const QJsonObject softkeys{{"hold_ms", holdMs},
                               {"disabled", disabled},
                               {"modes", softkeyModes},
                               {"function_names", functionNames},
                               {"speed_step", speedStep}};
    // A configured ICS icon table takes precedence over unrelated ISM/SM
    // repository templates. Never apply their channel map to ICS selectors.
    if (!icsOrder.isEmpty()) {
        // Available Functions: None=0, manual=1, motorized types=2..7.
        // A display-order position alone does not enable a missing/manual axis.
        for (auto it = icsTypes.begin(); it != icsTypes.end(); ++it)
            if (it.value().toInt() < 2)
                icsEnabled.insert(it.key(), false);
        return {{"schema", 2},
                {"modes", modes},
                {"profiles", profiles},
                {"axes", axes},
                {"softkeys", softkeys},
                {"seating_family", "ics"},
                {"axis_displays", QJsonObject()},
                {"axis_enabled", icsEnabled},
                {"ics_icon_order", icsOrder},
                {"ics_function_types", icsTypes}};
    }
    // Use one module family, never combine unrelated masks for an axis.
    const int family = !displays[0].isEmpty() ? 0 : !displays[1].isEmpty() ? 1 : 2;
    return {{"schema", 2},
            {"modes", modes},
            {"profiles", profiles},
            {"axes", axes},
            {"seating_family", family == 0   ? "ism"
                               : family == 1 ? "sm"
                                             : "cxsm"},
            {"axis_displays", displays[family]},
            {"axis_enabled", enabled[family]},
            {"softkeys", softkeys}};
}

QJsonObject configuration_labels(const RnetDocument &document, const ParameterCatalog &catalog) {
    std::vector<std::string> warnings;
    return configuration_labels(read_values(document, catalog, &warnings), catalog);
}
} // namespace rnet
