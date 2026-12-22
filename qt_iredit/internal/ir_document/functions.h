/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Meta.h"
#include "Node.h"
#include "Reader.h"
#include "TypeInfo.h"
#include "Writer.h"
#include "types.h"

namespace iredit::detail_ir_document {
/**
 * @brief Performs fail for the current operation.
 * @param message User-facing error text or fragment message identifier.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
[[noreturn]] void fail(const char *message);
} // namespace iredit::detail_ir_document

namespace iredit::detail_ir_document {
/**
 * @brief Returns the node value.
 * @param kind Kind supplied by the caller.
 * @return The node result.
 */
Value node(Node::Kind kind);
} // namespace iredit::detail_ir_document
