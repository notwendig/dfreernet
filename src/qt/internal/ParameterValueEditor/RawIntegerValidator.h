/**
 * @file RawIntegerValidator.h
 * @brief Qt validator enforcing a raw integer range and step.
 */
#pragma once
#include "types.h"

namespace rnet::qt::detail_ParameterValueEditor {
/**
 * @brief Qt validator enforcing a raw integer range and step.
 */
class RawIntegerValidator final : public QValidator {
    /**
     * @brief Min retained by this instance.
     */
    qint64 min_, max_ /**< @brief Max value or retained state. */,
        step_ /**< @brief Step value or retained state. */;

  public:
    /**
     * @brief Constructs qt validator enforcing a raw integer range and step.
     * @param min Inclusive minimum raw value.
     * @param max Inclusive maximum raw value.
     * @param step Allowed raw-value step.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    RawIntegerValidator(qint64 min, qint64 max, qint64 step, QObject *parent);
    /**
     * @brief Validates raw integer validator.
     * @param text Input or display text.
     * @param argument2 Argument2 supplied by the caller.
     * @return The validate result.
     */
    State validate(QString &text, int &argument2) const override;
};
} // namespace rnet::qt::detail_ParameterValueEditor
