/**
 * @file SeatingSelection.h
 * @brief Assembler for confirmed seating selectors and drawing fragments.
 */
#pragma once
#include "seating_selection.h"
#include <QByteArray>
#include <QSet>
#include <QtGlobal>

namespace attendant {
/**
 * @brief Assembler for confirmed seating selectors and drawing fragments.
 */
class SeatingSelection {
  public:
    /**
     * @brief Returns axis for this seating selection.
     * @return The axis result.
     */
    SeatAxis axis() const;
    /**
     * @brief Returns revision for this seating selection.
     * @return The revision result.
     */
    quint64 revision() const;
    /**
     * @brief Returns picture mask for this seating selection.
     * @return The picture mask result.
     */
    unsigned pictureMask() const;
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool receive(quint32 id, const QByteArray &data, qint64 now);

  private:
    /**
     * @brief Axis retained by this instance.
     */
    SeatAxis axis_ = SeatAxis::Unknown,
             pending_ /**< @brief Pending value or retained state. */ = SeatAxis::Unknown;
    /**
     * @brief Collecting retained by this instance.
     */
    bool collecting_ = false,
         haveSelector_ /**< @brief Have selector value or retained state. */ = false;
    /**
     * @brief Deadline retained by this instance.
     */
    qint64 deadline_ = 0;
    /**
     * @brief Revision retained by this instance.
     */
    quint64 revision_ = 0;
    /**
     * @brief Picture mask retained by this instance.
     */
    unsigned pictureMask_ = 0;
    /**
     * @brief Drawing retained by this instance.
     */
    QSet<unsigned> drawing_;
};
} // namespace attendant
