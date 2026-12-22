/**
 * @file StartupDialog.h
 * @brief Initial connection and file-selection dialog.
 */
#pragma once
#include <QDialog>

namespace rnet::qt {
/**
 * @brief Initial connection and file-selection dialog.
 */
class StartupDialog final : public QDialog {
  public:
    /**
     * @brief Constructs initial connection and file-selection dialog.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit StartupDialog(QWidget *parent = nullptr);
    /**
     * @brief Performs place on saved screen for startup dialog.
     */
    void placeOnSavedScreen();

  protected:
    /**
     * @brief Displays event.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void showEvent(QShowEvent *event) override;
};
} // namespace rnet::qt
