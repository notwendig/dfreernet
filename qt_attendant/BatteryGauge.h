/**
 * @file BatteryGauge.h
 * @brief Segmented battery widget with configurable low-battery flashing.
 */
#pragma once
#include <QWidget>

namespace attendant {
/**
 * @brief Segmented battery widget with configurable low-battery flashing.
 */
class BatteryGauge final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int percent READ percent WRITE setPercent)
  public:
    /**
     * @brief Constructs segmented battery widget with configurable low-battery flashing.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit BatteryGauge(QWidget *parent = nullptr);
    /**
     * @brief Returns percent for this battery gauge.
     * @return The percent result.
     */
    int percent() const;
    /**
     * @brief Updates percent.
     * @param value Value to read, display or apply.
     */
    void setPercent(int value);
    /**
     * @brief Returns the size hint value.
     * @return The size hint result.
     */
    QSize sizeHint() const override;

  protected:
    /**
     * @brief Paints the widget using its current display state.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void paintEvent(QPaintEvent *event) override;
    /**
     * @brief Performs change event for battery gauge.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;

  private:
    /**
     * @brief Percent retained by this instance.
     */
    int percent_ = -1;
    /**
     * @brief Updates description.
     */
    void updateDescription();
};
} // namespace attendant
