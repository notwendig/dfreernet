/**
 * @file ChangedValueDelegate.h
 * @brief Item delegate highlighting values changed from their loaded state.
 */
#pragma once
#include "types.h"
#include <functional>

namespace rnet::qt::detail_window {
/**
 * @brief Item delegate highlighting values changed from their loaded state.
 */
class ChangedValueDelegate final : public QStyledItemDelegate {
  public:
    /**
     * @brief Factory retained by this instance.
     */
    std::function<ParameterValueEditor *(int, QWidget *)> factory;
    /**
     * @brief Commit retained by this instance.
     */
    std::function<void(int, const QString &)> commit;
    using QStyledItemDelegate::QStyledItemDelegate;
    /**
     * @brief Creates editor.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @param argument2 Argument2 supplied by the caller.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     * @return The create editor result.
     */
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &argument2,
                          const QModelIndex &index) const override;
    /**
     * @brief Updates editor data.
     * @param argument1 Argument1 supplied by the caller.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     */
    void setEditorData(QWidget *argument1, const QModelIndex &index) const override;
    /**
     * @brief Updates model data.
     * @param widget Widget supplied by the caller.
     * @param argument2 Argument2 supplied by the caller.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     */
    void setModelData(QWidget *widget, QAbstractItemModel *argument2,
                      const QModelIndex &index) const override;
    /**
     * @brief Filters events relevant to this component.
     * @param object Object identifier or borrowed Qt object.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *object, QEvent *event) override;

  protected:
    /**
     * @brief Performs init style option for changed value delegate.
     * @param option Option supplied by the caller.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     */
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override;
};
} // namespace rnet::qt::detail_window
