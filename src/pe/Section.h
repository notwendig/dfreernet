/**
 * @file Section.h
 * @brief Virtual and raw address range of a pe section.
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Virtual and raw address range of a PE section.
 */
struct Section { /**
                  * @brief Address retained by this instance.
                  */
    std::uint32_t address, size /**< @brief Size value or retained state. */,
        offset /**< @brief Offset value or retained state. */,
        raw_size /**< @brief Raw size value or retained state. */;
};
} // namespace rnet
