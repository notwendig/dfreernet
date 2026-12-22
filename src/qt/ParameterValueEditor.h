/**
 * @file ParameterValueEditor.h
 * @brief Value editor selected from catalog type, choices and numeric limits.
 */
#pragma once
#include "../document/DocumentValue.h"
#include "../values.h"
#include <QWidget>
#include <functional>

class QLineEdit;
class QComboBox;

namespace rnet::qt {
/**
 * @brief Value editor selected from catalog type, choices and numeric limits.
 */
class ParameterValueEditor final : public QWidget {
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    const ParameterCatalog &catalog_;
    /**
     * @brief Definition retained by this instance.
     */
    ParameterDefinition definition_;
    /**
     * @brief Value retained by this instance.
     */
    DocumentValue value_;
    /**
     * @brief Line retained by this instance.
     */
    QLineEdit *line_ = nullptr;
    /**
     * @brief Combo retained by this instance.
     */
    QComboBox *combo_ = nullptr;
    /**
     * @brief Minimum retained by this instance.
     */
    qint64 minimum_ = 0, maximum_ /**< @brief Maximum value or retained state. */ = 0,
           step_ /**< @brief Step value or retained state. */ = 1;
    /**
     * @brief Refreshes parameter value editor.
     */
    void refresh();
    /**
     * @brief Steps parameter value editor.
     * @param direction Direction supplied by the caller.
     */
    void step(int direction);

  public:
    /**
     * @brief Constructs value editor selected from catalog type, choices and numeric limits.
     * @param p P supplied by the caller.
     * @param v Value to encode or apply.
     * @param catalog Catalog supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    ParameterValueEditor(const ParameterDefinition &p, const DocumentValue &v,
                         const ParameterCatalog &catalog, QWidget *parent = nullptr);
    /**
     * @brief Returns raw value for this parameter value editor.
     * @return The raw value result.
     */
    QString rawValue() const;
    /**
     * @brief Returns valid for this parameter value editor.
     * @param error Error supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool valid(QString *error = nullptr) const;
    /**
     * @brief Validity changed retained by this instance.
     */
    std::function<void()> validityChanged;
};
} // namespace rnet::qt
