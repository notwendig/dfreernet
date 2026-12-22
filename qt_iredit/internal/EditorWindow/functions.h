/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Edit.h"
#include "types.h"

namespace iredit::detail_EditorWindow {
/**
 * @brief Returns the text value.
 * @param s S supplied by the caller.
 * @return The text result.
 */
QString text(const char *s);
} // namespace iredit::detail_EditorWindow
