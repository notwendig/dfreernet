/**
 * @file RawIntegerValidator.cpp
 * @brief Qt validator enforcing a raw integer range and step.
 */
#include "RawIntegerValidator.h"
#include "functions.h"

namespace rnet::qt::detail_ParameterValueEditor {
RawIntegerValidator::RawIntegerValidator(qint64 min, qint64 max, qint64 step, QObject *parent)
    : QValidator(parent), min_(min), max_(max), step_(step) {}

QValidator::State RawIntegerValidator::validate(QString &text, int &) const {
    if (text.isEmpty() || text == "-")
        return Intermediate;
    int start = text.startsWith('-') ? 1 : 0;
    for (int i = start; i < text.size(); ++i)
        if (text[i] < '0' || text[i] > '9')
            return Invalid;
    bool ok = false;
    auto value = text.toLongLong(&ok);
    return ok && value >= min_ && value <= max_ && (!step_ || (value - min_) % step_ == 0)
               ? Acceptable
               : Intermediate;
}
} // namespace rnet::qt::detail_ParameterValueEditor
