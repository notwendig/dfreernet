/**
 * @file RndDecoder.h
 * @brief Bounds-checked decoder for bundled parameter-catalog records.
 */
#pragma once
#include "../pe/PeImage.h"
#include "../pe_image.h"
#include <array>
#include <cstdint>

namespace rnet {
/**
 * @brief Bounds-checked decoder for bundled parameter-catalog records.
 */
class RndDecoder {
    /**
     * @brief P retained by this instance.
     */
    std::array<std::uint32_t, 18> p_{};
    /**
     * @brief S retained by this instance.
     */
    std::array<std::uint32_t, 1024> s_{};
    /**
     * @brief Performs initialize for rnd decoder.
     */
    void initialize();
    /**
     * @brief Returns f for this rnd decoder.
     * @param x Horizontal joystick value.
     * @return The f result.
     */
    std::uint32_t f(std::uint32_t x) const;
    /**
     * @brief Returns enc for this rnd decoder.
     * @param l L supplied by the caller.
     * @param r R supplied by the caller.
     */
    void enc(std::uint32_t &l, std::uint32_t &r) const;
    /**
     * @brief Returns dec for this rnd decoder.
     * @param l L supplied by the caller.
     * @param r R supplied by the caller.
     */
    void dec(std::uint32_t &l, std::uint32_t &r) const;

  public:
#ifdef __linux__
    /**
     * @brief Constructs bounds-checked decoder for bundled parameter-catalog records.
     */
    RndDecoder(); // Standard constants from bundled project resources.
#endif
                  // Read the standard Blowfish pi constants from the installed original image.
    /**
     * @brief Constructs bounds-checked decoder for bundled parameter-catalog records.
     * @param original Original supplied by the caller.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit RndDecoder(const PeImage &original);
    /**
     * @brief Returns decode for this rnd decoder.
     * @param encrypted Encrypted supplied by the caller.
     * @return The decode result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    Bytes decode(const Bytes &encrypted) const;
    /**
     * @brief Returns the file key value.
     * @return The file key result.
     */
    static std::array<std::uint8_t, 31> file_key();
};
} // namespace rnet
