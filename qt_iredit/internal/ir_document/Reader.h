/**
 * @file Reader.h
 * @brief Bounded nrbf reader that never instantiates .net types or deserialization hooks.
 */
#pragma once
#include "Meta.h"
#include "TypeInfo.h"
#include "types.h"

namespace iredit::detail_ir_document {
/**
 * @brief Bounded NRBF reader that never instantiates .NET types or deserialization hooks.
 */
class Reader {
    /**
     * @brief Data retained by this instance.
     */
    QByteArray data_;
    /**
     * @brief Pos retained by this instance.
     */
    int pos_ = 0, depth_ /**< @brief Depth value or retained state. */ = 0,
        records_ /**< @brief Records value or retained state. */ = 0;
    /**
     * @brief Objects retained by this instance.
     */
    QHash<int, Value> objects_;
    /**
     * @brief Meta retained by this instance.
     */
    QHash<int, Meta> meta_;
    /**
     * @brief Libraries retained by this instance.
     */
    QHash<int, QString> libraries_;
    /**
     * @brief Returns the byte value.
     * @return The byte result.
     */
    quint8 byte();
    /**
     * @brief Returns the integer value.
     * @return The integer result.
     */
    int integer();
    /**
     * @brief Returns the length value.
     * @param n Number of bytes or elements.
     * @return The length result.
     */
    int length(int n);
    /**
     * @brief Returns the string value.
     * @return The string result.
     */
    QString string();
    /**
     * @brief Returns the type info value.
     * @param kind Kind supplied by the caller.
     * @return The type info result.
     */
    TypeInfo typeInfo(quint8 kind);
    /**
     * @brief Returns the primitive value.
     * @param type Type supplied by the caller.
     * @return The primitive result.
     */
    Value primitive(quint8 type);
    /**
     * @brief Adds reader.
     * @param id Protocol, parameter or resource identifier.
     * @param v Value to encode or apply.
     */
    void add(int id, const Value &v);
    /**
     * @brief Returns the array values value.
     * @param count Number of bytes, elements or records.
     * @return The array values result.
     */
    QVector<Value> arrayValues(int count);
    /**
     * @brief Returns the object value.
     * @param id Protocol, parameter or resource identifier.
     * @param m M supplied by the caller.
     * @return The object result.
     */
    Value object(int id, const Meta &m);
    /**
     * @brief Returns the record value.
     * @return The record result.
     */
    Value record();
    /**
     * @brief Returns the record body value.
     * @return The record body result.
     */
    Value recordBody();

  public:
    /**
     * @brief Constructs bounded nrbf reader that never instantiates .net types or deserialization
     * hooks.
     * @param data Input bytes or value data for the operation.
     */
    explicit Reader(const QByteArray &data);
    /**
     * @brief Returns the root value.
     * @return The root result.
     */
    Value root();
    /**
     * @brief Returns resolve for this reader.
     * @param v Value to encode or apply.
     * @return The resolve result.
     */
    Value resolve(Value v) const;
    /**
     * @brief Returns field for this reader.
     * @param v Value to encode or apply.
     * @param name Display, object or resource name.
     * @return The field result.
     */
    Value field(Value v, const QString &name) const;
    /**
     * @brief Returns number for this reader.
     * @param v Value to encode or apply.
     * @return The number result.
     */
    int number(Value v) const;
    /**
     * @brief Returns list for this reader.
     * @param v Value to encode or apply.
     * @return The list result.
     */
    QVector<Value> list(Value v) const;
    /**
     * @brief Returns bytes for this reader.
     * @param v Value to encode or apply.
     * @return The bytes result.
     */
    QByteArray bytes(Value v) const;
};
} // namespace iredit::detail_ir_document
