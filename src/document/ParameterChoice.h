/**
 * @file ParameterChoice.h
 * @brief Raw numeric choice and its display label.
 */
#pragma once
#include "../access.h"
#include <cstdint>
#include <string>

namespace rnet {
/**
 * @brief Raw numeric choice and its display label.
 */
struct ParameterChoice {    /**
                             * @brief Value retained by this instance.
                             */
    std::int64_t value = 0; /**
                             * @brief Label retained by this instance.
                             */
    std::u16string label;
};
} // namespace rnet
