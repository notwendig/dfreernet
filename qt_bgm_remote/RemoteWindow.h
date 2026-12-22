/**
 * @file RemoteWindow.h
 * @brief Ble connection and bgm operation window for remote clients.
 */
#pragma once
#include <QWidget>
#include <memory>

namespace Ui {
class RemoteWindow;
}

namespace attendant {
class RemoteClient;

/**
 * @brief BLE connection and BGM operation window for remote clients.
 */
class RemoteWindow final : public QWidget {
    Q_OBJECT
  public:
    /**
     * @brief Constructs ble connection and bgm operation window for remote clients.
     * @param client Client supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit RemoteWindow(RemoteClient *client, QWidget *parent = nullptr);
    /**
     * @brief Releases the resources owned by this remote window instance.
     */
    ~RemoteWindow() override;

  protected:
    /**
     * @brief Handles the Qt event while preserving the widget’s input barriers.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool event(QEvent *event) override;
    /**
     * @brief Handles window closure and any required control-return barrier.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void closeEvent(QCloseEvent *event) override;

  private:
    /**
     * @brief Ui retained by this instance.
     */
    std::unique_ptr<Ui::RemoteWindow> ui_;
    /**
     * @brief Client retained by this instance.
     */
    RemoteClient *client_;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = false, refreshing_ /**< @brief Refreshing value or retained state. */ = false;
    /**
     * @brief Generation retained by this instance.
     */
    quint32 generation_ = 0;
    /**
     * @brief Refreshes remote window.
     */
    void refresh();
    /**
     * @brief Performs sync active for remote window.
     */
    void syncActive();
};
} // namespace attendant
