/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "IrEditorTest.h"
#include "types.h"

namespace detail_ir_editor_test {
/**
 * @brief Returns the example value.
 * @return The example result.
 */
QString example();
} // namespace detail_ir_editor_test

namespace detail_ir_editor_test {
/**
 * @brief Returns the sample value.
 * @return The sample result.
 */
Document sample();
} // namespace detail_ir_editor_test

namespace detail_ir_editor_test {
/**
 * @brief Performs same for the current operation.
 * @param a A supplied by the caller.
 * @param b Repository entry or document to compare.
 */
void same(const Document &a, const Document &b);
} // namespace detail_ir_editor_test
