/**
 * @file Edit.h
 * @brief Undo command retaining the before/after ir document and selection.
 */
#pragma once
#include "types.h"
#include <functional>

namespace iredit::detail_EditorWindow {
/**
 * @brief Undo command retaining the before/after IR document and selection.
 */
class Edit final : public QUndoCommand {
    /**
     * @brief Apply retained by this instance.
     */
    std::function<void(const Document &, int)> apply_;
    /**
     * @brief Before retained by this instance.
     */
    Document before_, after_ /**< @brief After value or retained state. */;
    /**
     * @brief Old retained by this instance.
     */
    int old_, next_ /**< @brief Next value or retained state. */;

  public:
    /**
     * @brief Constructs undo command retaining the before/after ir document and selection.
     * @param apply Apply supplied by the caller.
     * @param before Original verified document or repository entry.
     * @param after Requested replacement document or repository entry.
     * @param oldSelection Old selection supplied by the caller.
     * @param newSelection New selection supplied by the caller.
     * @param label User-visible label.
     */
    Edit(std::function<void(const Document &, int)> apply, Document before, Document after,
         int oldSelection, int newSelection, const QString &label);
    /**
     * @brief Performs undo for edit.
     */
    void undo() override;
    /**
     * @brief Performs redo for edit.
     */
    void redo() override;
};
} // namespace iredit::detail_EditorWindow
