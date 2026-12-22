/**
 * @file ConfiguredNames.cpp
 * @brief Validated display names, axis availability and softkey configuration.
 */

#include "ConfiguredNames.h"

namespace attendant {
bool ConfiguredNames::load(const QJsonObject &object) {
    const auto schema = object.value("schema");
    if (schema != QJsonValue(1) && schema != QJsonValue(2))
        return false;
    QMap<int, QString> modes, profiles, axes;
    auto read = [&](const char *key, int first, int last, QMap<int, QString> &out) {
        if (!object.value(key).isObject())
            return false;
        const auto map = object.value(key).toObject();
        if (map.size() > last - first + 1)
            return false;
        for (auto it = map.begin(); it != map.end(); ++it) {
            bool ok = false;
            const int index = it.key().toInt(&ok);
            if (!ok || index < first || index > last || QString::number(index) != it.key() ||
                !it.value().isString())
                return false;
            const auto name = it.value().toString().simplified();
            if (name.isEmpty() || name.size() > 96)
                return false;
            out.insert(index, name);
        }
        return true;
    };
    if (!read("modes", 0, 7, modes) || !read("profiles", 0, 7, profiles) ||
        !read("axes", 0x20, 0x2f, axes))
        return false;
    QJsonObject displays;
    if (schema == QJsonValue(2) || object.contains("axis_displays")) {
        if (!object.value("axis_displays").isObject())
            return false;
        displays = object.value("axis_displays").toObject();
        if (displays.size() > 16)
            return false;
        for (auto it = displays.begin(); it != displays.end(); ++it) {
            bool ok = false;
            const auto code = it.key().toInt(&ok);
            const auto v = it.value();
            if (!ok || code < 32 || code > 47 || QString::number(code) != it.key() ||
                !v.isDouble() || v.toDouble() != v.toInt(-1) || v.toInt(-1) < 0 || v.toInt(-1) > 63)
                return false;
        }
    }
    const bool ics = object.value("seating_family").toString() == "ics";
    QJsonObject availability, order;
    if (ics) {
        if (!object.value("ics_icon_order").isObject())
            return false;
        order = object.value("ics_icon_order").toObject();
        if (order.size() > 16)
            return false;
        for (auto it = order.begin(); it != order.end(); ++it) {
            bool ok = false;
            const int code = it.key().toInt(&ok);
            const auto v = it.value();
            if (!ok || code < 32 || code > 47 || it.key() != QString::number(code) ||
                !v.isDouble() || v.toDouble() != v.toInt(-1) || v.toInt(-1) < 0 || v.toInt(-1) > 16)
                return false;
            availability.insert(it.key(), v.toInt() > 0);
        }
        // ICS order positions are never interpreted as picture masks.
        displays = {};
    }
    if (object.contains("axis_enabled")) {
        if (!object.value("axis_enabled").isObject())
            return false;
        const auto enabled = object.value("axis_enabled").toObject();
        if (enabled.size() > 16)
            return false;
        for (auto it = enabled.begin(); it != enabled.end(); ++it) {
            bool ok = false;
            const int code = it.key().toInt(&ok);
            if (!ok || code < 32 || code > 47 || it.key() != QString::number(code) ||
                !it.value().isBool())
                return false;
        }
        if (ics && !enabled.isEmpty())
            for (auto it = availability.begin(); it != availability.end(); ++it)
                it.value() = it.value().toBool() && enabled.value(it.key()).toBool();
        // An explicit assignment map must confirm the same family's axis.
        if (!enabled.isEmpty())
            for (auto it = displays.begin(); it != displays.end(); ++it)
                if (!enabled.value(it.key()).toBool())
                    it.value() = 0;
    }
    if (!ics)
        for (auto it = displays.begin(); it != displays.end(); ++it)
            availability.insert(it.key(), it.value().toInt() > 0);
    QJsonObject softkeys;
    if (object.contains("softkeys")) {
        if (!object.value("softkeys").isObject())
            return false;
        softkeys = object.value("softkeys").toObject();
        const auto hold = softkeys.value("hold_ms"), step = softkeys.value("speed_step");
        if (!hold.isDouble() || hold.toDouble() != hold.toInt() || hold.toInt() < 300 ||
            hold.toInt() > 5000 || !step.isDouble() || step.toDouble() != step.toInt() ||
            step.toInt() < 1 || step.toInt() > 80)
            return false;
        if (!softkeys.value("disabled").isArray() ||
            softkeys.value("disabled").toArray().size() != 4)
            return false;
        for (const auto &flag : softkeys.value("disabled").toArray())
            if (!flag.isBool())
                return false;
        if (!softkeys.value("modes").isObject() || softkeys.value("modes").toObject().size() > 8)
            return false;
        const auto bindings = softkeys.value("modes").toObject();
        for (auto it = bindings.begin(); it != bindings.end(); ++it) {
            bool ok = false;
            const int mode = it.key().toInt(&ok);
            if (!ok || mode < 0 || mode > 7 || it.key() != QString::number(mode) ||
                !it.value().isArray() || it.value().toArray().size() != 4)
                return false;
            for (const auto &key : it.value().toArray()) {
                if (!key.isObject())
                    return false;
                for (const auto *kind : {"short", "long"}) {
                    const auto code = key.toObject().value(kind);
                    if (!code.isDouble() || code.toDouble() != code.toInt(-1) ||
                        code.toInt(-1) < 0 || code.toInt(-1) > 255)
                        return false;
                }
            }
        }
        if (!softkeys.value("function_names").isObject() ||
            softkeys.value("function_names").toObject().size() > 255)
            return false;
        const auto labels = softkeys.value("function_names").toObject();
        for (auto it = labels.begin(); it != labels.end(); ++it) {
            bool ok = false;
            const int code = it.key().toInt(&ok);
            if (!ok || code < 0 || code > 254 || it.key() != QString::number(code) ||
                !it.value().isString() || it.value().toString().size() > 96)
                return false;
        }
    }
    modes_ = modes;
    profiles_ = profiles;
    axes_ = axes;
    displays_ = displays;
    availability_ = availability;
    order_ = order;
    softkeys_ = softkeys;
    ics_ = ics;
    loaded_ = true;
    return true;
}

QString ConfiguredNames::mode(int oneBased) const {
    return modes_.value(oneBased - 1);
}

QString ConfiguredNames::profile(int oneBased) const {
    return profiles_.value(oneBased - 1);
}

QString ConfiguredNames::axis(unsigned code) const {
    return axes_.value(int(code));
}

QJsonObject ConfiguredNames::axisDisplays() const {
    return displays_;
}

QJsonObject ConfiguredNames::availability() const {
    return availability_;
}

QJsonObject ConfiguredNames::iconOrder() const {
    return order_;
}

bool ConfiguredNames::ics() const {
    return ics_;
}

QJsonObject ConfiguredNames::softkeys() const {
    return softkeys_;
}

bool ConfiguredNames::loaded() const {
    return loaded_;
}
} // namespace attendant
