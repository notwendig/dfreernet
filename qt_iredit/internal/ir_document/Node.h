/**
 * @file Node.h
 * @brief Bounded nrbf value record used by the ir serializer.
 */
#pragma once
#include "types.h"

namespace iredit::detail_ir_document {
/**
 * @brief Bounded NRBF value record used by the IR serializer.
 */
struct Node {
    /** @brief Supported states or choices for kind. */
    enum Kind { /** @brief Null state or value. */ Null,
                /** @brief Number state or value. */ Number,
                /** @brief Ref state or value. */ Ref,
                /** @brief String state or value. */ String,
                /** @brief Object state or value. */ Object,
                /** @brief Array state or value. */ Array,
                /** @brief Bytes state or value. */ Bytes } kind =
        Null; /**< @brief Active value representation. */

    /**
     * @brief Number retained by this instance.
     */
    int number = 0;
    /**
     * @brief Text retained by this instance.
     */
    QString text;
    /**
     * @brief Fields retained by this instance.
     */
    QHash<QString, Value> fields;
    /**
     * @brief Values retained by this instance.
     */
    QVector<Value> values;
    /**
     * @brief Bytes retained by this instance.
     */
    QByteArray bytes;
};
} // namespace iredit::detail_ir_document
