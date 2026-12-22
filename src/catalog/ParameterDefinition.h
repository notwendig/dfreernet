/**
 * @file ParameterDefinition.h
 * @brief Catalog definition of a parameter, its type, bounds and presentation metadata.
 */
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace rnet {
/**
 * @brief Catalog definition of a parameter, its type, bounds and presentation metadata.
 */
struct ParameterDefinition {
    /**
     * @brief Key retained by this instance.
     */
    std::uint32_t key = 0, id /**< @brief Id value or retained state. */ = 0,
                  extra84 /**< @brief Extra84 value or retained state. */ = 0;
    /**
     * @brief Texts retained by this instance.
     */
    std::array<std::u16string, 6> texts;
    /**
     * @brief Flag24 retained by this instance.
     */
    bool flag24 = false;
    /**
     * @brief Metadata retained by this instance.
     */
    std::array<std::uint32_t, 13> metadata{},
        serialized_metadata /**< @brief Serialized metadata value or retained state. */ {};
    /**
     * @brief Signed storage retained by this instance.
     */
    bool signed_storage = false;
    /**
     * @brief Option texts retained by this instance.
     */
    std::array<std::u16string, 4> option_texts;
    /**
     * @brief Flag70 retained by this instance.
     */
    bool flag70 = false, flag71 /**< @brief Flag71 value or retained state. */ = false;
    /**
     * @brief Extension retained by this instance.
     */
    std::array<std::uint32_t, 4> extension{};
    /**
     * @brief Text88 retained by this instance.
     */
    std::u16string text88;
    /**
     * @brief Extra8c retained by this instance.
     */
    std::uint32_t extra8c = 0;
    /**
     * @brief Flagb0 retained by this instance.
     */
    bool flagb0 = false;
    /**
     * @brief Text90 retained by this instance.
     */
    std::u16string text90;
    /**
     * @brief Returns name for this parameter definition.
     * @return The name result.
     */
    const std::u16string &name() const;
    /**
     * @brief Returns help for this parameter definition.
     * @return The help result.
     */
    const std::u16string &help() const;
    /**
     * @brief Returns storage width for this parameter definition.
     * @return The storage width result.
     */
    std::uint32_t storage_width() const;
};
} // namespace rnet
