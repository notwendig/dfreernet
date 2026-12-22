/**
 * @file ReturnPendingWindow.cpp
 * @brief Window fixture whose close must wait for confirmed control return.
 */
#include "ReturnPendingWindow.h"
#include "functions.h"

bool ReturnPendingWindow::event(QEvent *event) {
    if (event->type() == QEvent::Close && !returnConfirmed) {
        event->ignore();
        return true;
    }
    return QWidget::event(event);
}
