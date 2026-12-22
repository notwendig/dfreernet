/**
 * @file DocumentValue.h
 * @brief Stored parameter value with its repository position and decoded representation.
 */
#pragma once
#include "../access.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace rnet {
/**
 * @brief Stored parameter value with its repository position and decoded representation.
 */
struct DocumentValue {
    /**
     * @brief File retained by this instance.
     */
    std::size_t file = 0, offset /**< @brief Offset value or retained state. */ = 0;
    /**
     * @brief Parameter retained by this instance.
     */
    std::uint32_t parameter = 0, width /**< @brief Width value or retained state. */ = 0;
    /**
     * @brief Group retained by this instance.
     */
    unsigned group = 0, profile /**< @brief Profile value or retained state. */ = 0,
             section /**< @brief Section value or retained state. */ = 0,
             element /**< @brief Element value or retained state. */ = 0;
    /**
     * @brief Numeric retained by this instance.
     */
    bool numeric = false;
    /**
     * @brief Number retained by this instance.
     */
    std::int64_t number = 0;
    /**
     * @brief Text retained by this instance.
     */
    std::u16string text;
};
} // namespace rnet
