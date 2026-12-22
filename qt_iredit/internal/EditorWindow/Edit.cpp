/**
 * @file Edit.cpp
 * @brief Undo command retaining the before/after ir document and selection.
 */
#include "Edit.h"
#include "functions.h"

namespace iredit::detail_EditorWindow {
Edit::Edit(std::function<void(const Document &, int)> apply, Document before, Document after,
           int oldSelection, int newSelection, const QString &label)
    : QUndoCommand(label), apply_(std::move(apply)), before_(std::move(before)),
      after_(std::move(after)), old_(oldSelection), next_(newSelection) {}

void Edit::undo() {
    apply_(before_, old_);
}

void Edit::redo() {
    apply_(after_, next_);
}
} // namespace iredit::detail_EditorWindow
