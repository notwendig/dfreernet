/**
 * @file TextResource.h
 * @brief Identified utf-16 resource string.
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Identified UTF-16 resource string.
 */
struct TextResource { /**
                       * @brief Id retained by this instance.
                       */
    std::uint32_t id; /**
                       * @brief Text retained by this instance.
                       */
    std::u16string text;
};
} // namespace rnet
