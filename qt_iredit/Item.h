/**
 * @file Item.h
 * @brief Ir menu entry containing a label and its infrared command.
 */
#pragma once
#include <QByteArray>
#include <QString>
#include <QVector>

namespace iredit {
/**
 * @brief IR menu entry containing a label and its infrared command.
 */
struct Item {
    /**
     * @brief Name retained by this instance.
     */
    QString name;
    /**
     * @brief Flags retained by this instance.
     */
    quint8 flags = 0;
    /**
     * @brief Parent retained by this instance.
     */
    quint8 parent = 0;
    /**
     * @brief Text index retained by this instance.
     */
    quint8 textIndex = 255;
    /**
     * @brief Codes retained by this instance.
     */
    QByteArray codes[2];
    /**
     * @brief Returns folder for this item.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool folder() const;
    /**
     * @brief Returns macro for this item.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool macro() const;
};
} // namespace iredit
