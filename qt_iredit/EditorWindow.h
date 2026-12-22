/**
 * @file EditorWindow.h
 * @brief Ir menu editor with validation, preview and undo history.
 */
#pragma once
#include "Document.h"
#include <QMainWindow>
#include <functional>
#include <stdexcept>

class QTreeWidget;
class QTreeWidgetItem;
class QLineEdit;
class QPlainTextEdit;
class QLabel;
class QComboBox;
class QPushButton;
class QUndoStack;

namespace iredit {
/**
 * @brief IR menu editor with validation, preview and undo history.
 */
class EditorWindow : public QMainWindow {
  public:
    /**
     * @brief Constructs ir menu editor with validation, preview and undo history.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit EditorWindow(QWidget *parent = nullptr);
    /**
     * @brief Opens file.
     * @param file Input or destination file.
     */
    void openFile(const QString &file);
    /**
     * @brief Updates translated labels for editor window.
     */
    void retranslate();
    /**
     * @brief Change language retained by this instance.
     */
    std::function<void(const QString &)> changeLanguage;

  protected:
    /**
     * @brief Handles window closure and any required control-return barrier.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void closeEvent(QCloseEvent *event) override;

  private:
    /**
     * @brief Document retained by this instance.
     */
    Document document_;
    /**
     * @brief File retained by this instance.
     */
    QString file_;
    /**
     * @brief Selected retained by this instance.
     */
    int selected_ = -1, slot_ /**< @brief Slot value or retained state. */ = 0;
    /**
     * @brief Pending retained by this instance.
     */
    bool pending_ = false, updating_ /**< @brief Updating value or retained state. */ = false,
         expandAll_ /**< @brief Expand all value or retained state. */ = true;
    /**
     * @brief Tree retained by this instance.
     */
    QTreeWidget *tree_;
    /**
     * @brief Name retained by this instance.
     */
    QLineEdit *name_;
    /**
     * @brief Pronto retained by this instance.
     */
    QPlainTextEdit *pronto_, *raw_ /**< @brief Raw value or retained state. */;
    /**
     * @brief Summary retained by this instance.
     */
    QLabel *summary_, *codeStatus_ /**< @brief Code status value or retained state. */;
    /**
     * @brief Slot box retained by this instance.
     */
    QComboBox *slotBox_;
    /**
     * @brief Apply retained by this instance.
     */
    QPushButton *apply_, *clear_ /**< @brief Clear value or retained state. */,
        *import_ /**< @brief Import value or retained state. */,
        *copy_ /**< @brief Copy value or retained state. */;
    /**
     * @brief Undo retained by this instance.
     */
    QUndoStack *undo_;
    /**
     * @brief Labels retained by this instance.
     */
    QList<QPair<QObject *, const char *>> labels_;
    /**
     * @brief Binds editor window.
     * @param object Object identifier or borrowed Qt object.
     * @param text Input or display text.
     */
    void bind(QObject *object, const char *text);
    /**
     * @brief Refreshes editor window.
     * @param selected Selected entry or mode.
     */
    void refresh(int selected);
    /**
     * @brief Selects editor window.
     * @param selected Selected entry or mode.
     */
    void select(int selected);
    /**
     * @brief Updates code status.
     */
    void updateCodeStatus();
    /**
     * @brief Applies editor.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool applyEditor();
    /**
     * @brief Performs change for editor window.
     * @param after Requested replacement document or repository entry.
     * @param selected Selected entry or mode.
     * @param label User-visible label.
     */
    void change(const Document &after, int selected, const QString &label);
    /**
     * @brief Returns the maybe save value.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool maybeSave();
    /**
     * @brief Saves editor window.
     * @param chooseFile Choose file supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool save(bool chooseFile);
    /**
     * @brief Adds device.
     */
    void addDevice();
    /**
     * @brief Adds command.
     */
    void addCommand();
    /**
     * @brief Removes entry.
     */
    void removeEntry();
    /**
     * @brief Returns error for this editor window.
     * @param e Borrowed Qt event or reported error.
     */
    void error(const std::exception &e);
};
} // namespace iredit
