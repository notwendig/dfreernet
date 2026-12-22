/**
 * @file SortItem.h
 * @brief Table item retaining a typed sorting value independently of its display text.
 */
#pragma once
#include "types.h"

namespace rnet::qt::detail_can_frame_table {
/**
 * @brief Table item retaining a typed sorting value independently of its display text.
 */
class SortItem final : public QTableWidgetItem {
  public:
    /** @brief Supported states or choices for kind. */
    enum class Kind { /** @brief Text state or value. */ Text,
                      /** @brief Integer state or value. */ Integer,
                      /** @brief Rate state or value. */ Rate };
    /**
     * @brief Constructs table item retaining a typed sorting value independently of its display
     * text.
     * @param kind Kind supplied by the caller.
     */
    explicit SortItem(Kind kind);
    /**
     * @brief Implements operator< for this value or view.
     * @param other Other supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool operator<(const QTableWidgetItem &other) const override;

  private:
    /**
     * @brief Kind retained by this instance.
     */
    Kind kind_;
};
} // namespace rnet::qt::detail_can_frame_table
