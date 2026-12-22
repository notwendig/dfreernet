/**
 * @file ChangedValueDelegate.cpp
 * @brief Item delegate highlighting values changed from their loaded state.
 */
#include "ChangedValueDelegate.h"
#include "functions.h"

namespace rnet::qt::detail_window {
QWidget *ChangedValueDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                            const QModelIndex &index) const {
    if (!(index.flags() & Qt::ItemIsEditable) || !factory)
        return nullptr;
    auto *editor = factory(index.data(Qt::UserRole).toInt(), parent);
    if (!editor)
        return nullptr;
    editor->setProperty("valueIndex", index.data(Qt::UserRole));
    editor->installEventFilter(const_cast<ChangedValueDelegate *>(this));
    for (auto *child : editor->findChildren<QWidget *>())
        child->installEventFilter(const_cast<ChangedValueDelegate *>(this));
    return editor;
}

void ChangedValueDelegate::setEditorData(QWidget *, const QModelIndex &) const {}

void ChangedValueDelegate::setModelData(QWidget *widget, QAbstractItemModel *,
                                        const QModelIndex &) const {
    auto *editor = dynamic_cast<ParameterValueEditor *>(widget);
    if (!editor || !editor->valid() || editor->property("committing").toBool())
        return;
    const auto input = editor->rawValue();
    editor->setProperty("committing", true);
    if (commit)
        commit(editor->property("valueIndex").toInt(), input);
}

bool ChangedValueDelegate::eventFilter(QObject *object, QEvent *event) {
    auto *parent = object;
    while (parent && !dynamic_cast<ParameterValueEditor *>(parent))
        parent = parent->parent();
    auto *editor = dynamic_cast<ParameterValueEditor *>(parent);
    if (!editor)
        return QStyledItemDelegate::eventFilter(object, event);
    if (editor->property("committing").toBool())
        return false;
    if (event->type() == QEvent::KeyPress && !QApplication::activePopupWidget()) {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Escape) {
            editor->setProperty("committing", true);
            emit closeEditor(editor, QAbstractItemDelegate::RevertModelCache);
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter ||
            key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
            QString error;
            if (!editor->valid(&error)) {
                QToolTip::showText(editor->mapToGlobal(QPoint()), error, editor);
                return true;
            }
            QPointer<ParameterValueEditor> guard(editor);
            emit commitData(editor);
            if (guard)
                emit closeEditor(editor, QAbstractItemDelegate::NoHint);
            return true;
        }
    }
    if (event->type() == QEvent::FocusOut && !QApplication::activePopupWidget()) {
        QPointer<ParameterValueEditor> guard(editor);
        QTimer::singleShot(0, this, [this, guard] {
            if (!guard || guard->property("committing").toBool() ||
                QApplication::activePopupWidget())
                return;
            auto *focus = QApplication::focusWidget();
            if (focus && (focus == guard || guard->isAncestorOf(focus)))
                return;
            QString error;
            if (guard->valid(&error))
                emit commitData(guard);
            else
                QToolTip::showText(guard->mapToGlobal(QPoint()), error, guard);
            if (guard)
                emit closeEditor(guard, QAbstractItemDelegate::NoHint);
        });
        return false;
    }
    return false;
}

void ChangedValueDelegate::initStyleOption(QStyleOptionViewItem *option,
                                           const QModelIndex &index) const {
    QStyledItemDelegate::initStyleOption(option, index);
    if (index.data(Qt::FontRole).value<QFont>().bold() &&
        index.data(Qt::ForegroundRole).value<QColor>() == QColor(Qt::red))
        option->palette.setColor(QPalette::HighlightedText, Qt::red);
}
} // namespace rnet::qt::detail_window
