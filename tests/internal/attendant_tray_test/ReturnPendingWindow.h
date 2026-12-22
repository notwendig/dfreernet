/**
 * @file ReturnPendingWindow.h
 * @brief Window fixture whose close must wait for confirmed control return.
 */
#pragma once
#include "types.h"

/**
 * @brief Window fixture whose close must wait for confirmed control return.
 */
class ReturnPendingWindow : public QWidget {
  public:
    /**
     * @brief Return confirmed retained by this instance.
     */
    bool returnConfirmed = false;

  protected:
    /**
     * @brief Handles the Qt event while preserving the widget’s input barriers.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool event(QEvent *event) override;
};
