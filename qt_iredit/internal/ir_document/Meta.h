/**
 * @file Meta.h
 * @brief Nrbf object schema with member names and types.
 */
#pragma once
#include "TypeInfo.h"
#include "types.h"

namespace iredit::detail_ir_document {
/**
 * @brief NRBF object schema with member names and types.
 */
struct Meta {          /**
                        * @brief Name retained by this instance.
                        */
    QString name;      /**
                        * @brief Names retained by this instance.
                        */
    QStringList names; /**
                        * @brief Types retained by this instance.
                        */
    QVector<TypeInfo> types;
};
} // namespace iredit::detail_ir_document
