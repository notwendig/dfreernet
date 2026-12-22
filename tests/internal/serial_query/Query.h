/**
 * @file Query.h
 * @brief Bounded serial-number query progress and expected reply.
 */
#pragma once
#include "types.h"
#include <array>

namespace detail_serial_query {
/**
 * @brief Bounded serial-number query progress and expected reply.
 */
struct Query {
    /**
     * @brief Fd retained by this instance.
     */
    int fd = -1;
    /**
     * @brief Heartbeat retained by this instance.
     */
    std::array<unsigned char, 8> heartbeat{}; /**
                                               * @brief Have heartbeat retained by this instance.
                                               */
    bool have_heartbeat = false;
    /**
     * @brief Releases the resources owned by this query instance.
     */
    ~Query();
    /**
     * @brief Reads query.
     * @param node Controller node identifier.
     * @param odi POP object dictionary index.
     * @param value Value to read, display or apply.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    bool read(unsigned node, unsigned odi, unsigned &value);
};
} // namespace detail_serial_query
