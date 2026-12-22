/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Exchange.h"
#include "types.h"

namespace attendant::detail_StartupConfig {
/**
 * @brief Exchanges shared by this implementation.
 */
inline constexpr std::array<Exchange, 7> exchanges{
    {{"2380000010000000", "4080000000000000", false},
     {"4380000000000000", "2080000010000000", false},
     {"2381000006000100", "4081000000000000", false},
     {"438f000000000000", "208f000000000000", true},
     {"2381000002000000", "4081000000000000", false},
     {"438f000000000000", "208f000000000000", true},
     {"2380000000000000", "4080000000000000", false}}};
} // namespace attendant::detail_StartupConfig

namespace attendant::detail_StartupConfig {
/**
 * @brief Requests at.
 * @param index Item or byte position.
 * @return The request at result.
 */
QString requestAt(int index);
} // namespace attendant::detail_StartupConfig
