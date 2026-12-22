/**
 * @file TypeInfo.h
 * @brief Serialized nrbf member type and associated metadata.
 */
#pragma once
#include "types.h"

namespace iredit::detail_ir_document {
/**
 * @brief Serialized NRBF member type and associated metadata.
 */
struct TypeInfo { /**
                   * @brief Type retained by this instance.
                   */
    quint8 type = 0, primitive /**< @brief Primitive value or retained state. */ =
                         0; /**
                             * @brief Name retained by this instance.
                             */
    QString name;           /**
                             * @brief Library retained by this instance.
                             */
    int library = 0;
};
} // namespace iredit::detail_ir_document
