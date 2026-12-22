/**
 * @file Writer.h
 * @brief Writer.
 */
#pragma once
#include "TypeInfo.h"
#include "types.h"
#include <functional>

namespace iredit::detail_ir_document {
/**
 * @brief NRBF serializer for IR menu documents.
 */
class Writer {
    /**
     * @brief Data retained by this instance.
     */
    QByteArray data_;
    /**
     * @brief Next retained by this instance.
     */
    int next_ = 3;
    /**
     * @brief Pending retained by this instance.
     */
    QVector<std::function<void()>> pending_;
    /**
     * @brief Performs byte for writer.
     * @param b Input byte buffer or primitive value.
     */
    void byte(int b);
    /**
     * @brief Performs integer for writer.
     * @param n Number of bytes or elements.
     */
    void integer(int n);
    /**
     * @brief Performs string for writer.
     * @param s S supplied by the caller.
     */
    void string(const QString &s);
    /**
     * @brief Performs reference for writer.
     * @param write Write supplied by the caller.
     */
    void reference(std::function<void(int)> write);
    /**
     * @brief Performs type info for writer.
     * @param t Input value used by the operation.
     */
    void typeInfo(const TypeInfo &t);
    /**
     * @brief Performs klass for writer.
     * @param id Protocol, parameter or resource identifier.
     * @param name Display, object or resource name.
     * @param names Names supplied by the caller.
     * @param types Types supplied by the caller.
     * @param system System supplied by the caller.
     */
    void klass(int id, const QString &name, const QStringList &names,
               const QVector<TypeInfo> &types, bool system = false);
    /**
     * @brief Performs byte list for writer.
     * @param id Protocol, parameter or resource identifier.
     * @param b Input byte buffer or primitive value.
     */
    void byteList(int id, const QByteArray &b);
    /**
     * @brief Performs item for writer.
     * @param id Protocol, parameter or resource identifier.
     * @param i I supplied by the caller.
     */
    void item(int id, const Item &i);

  public:
    /**
     * @brief Serializes or transmits the validated data.
     * @param d D supplied by the caller.
     * @return The write result.
     */
    QByteArray write(const Document &d);
};
} // namespace iredit::detail_ir_document
