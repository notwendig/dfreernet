/**
 * @file Resource.h
 * @brief Typed pe resource identified by name and language.
 */
#pragma once
#include "../pe_image.h"
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Typed PE resource identified by name and language.
 */
struct Resource {                                                        /**
                                                                          * @brief Type retained by this instance.
                                                                          */
    std::string type, name /**< @brief Name value or retained state. */; /**
                                                                          * @brief Language retained
                                                                          * by this instance.
                                                                          */
    std::uint32_t language;                                              /**
                                                                          * @brief Bytes retained by this instance.
                                                                          */
    Bytes bytes;
};
} // namespace rnet
