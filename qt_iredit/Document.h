/**
 * @file Document.h
 * @brief Ir menu document with its ordered command entries.
 */
#pragma once
#include "Item.h"
#include <QByteArray>
#include <QString>
#include <QVector>

namespace iredit {
/**
 * @brief IR menu document with its ordered command entries.
 */
struct Document {
    /**
     * @brief Items retained by this instance.
     */
    QVector<Item> items;
    /**
     * @brief Shortcuts retained by this instance.
     */
    QByteArray shortcuts = QByteArray(8, char(255));
    /**
     * @brief Returns validate for this document.
     */
    void validate() const;
    /**
     * @brief Updates code.
     * @param item Item supplied by the caller.
     * @param slot Slot supplied by the caller.
     * @param code Protocol code or raw value.
     */
    void setCode(int item, int slot, const QByteArray &code);
    /**
     * @brief Adds folder.
     * @param name Display, object or resource name.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @return The add folder result.
     */
    int addFolder(const QString &name, int parent = -1);
    /**
     * @brief Adds command.
     * @param name Display, object or resource name.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @return The add command result.
     */
    int addCommand(const QString &name, int parent);
    /**
     * @brief Removes document.
     * @param item Item supplied by the caller.
     */
    void remove(int item);
    /**
     * @brief Returns rnir3 for this document.
     * @return The rnir3 result.
     */
    QByteArray rnir3() const;
    /**
     * @brief Returns the from rnir3 value.
     * @param data Input bytes or value data for the operation.
     * @return The from rnir3 result.
     */
    static Document fromRnir3(const QByteArray &data);
    /**
     * @brief Returns json for this document.
     * @return The json result.
     */
    QByteArray json() const;
    /**
     * @brief Returns the from json value.
     * @param data Input bytes or value data for the operation.
     * @return The from json result.
     */
    static Document fromJson(const QByteArray &data);
    /**
     * @brief Loads and validates the supplied configuration or document.
     * @param file Input or destination file.
     * @return The load result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    static Document load(const QString &file);
    /**
     * @brief Returns save for this document.
     * @param file Input or destination file.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void save(const QString &file) const;
};
} // namespace iredit
