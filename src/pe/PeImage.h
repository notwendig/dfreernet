/**
 * @file PeImage.h
 * @brief Bounds-checked inspector for pe sections, imports and application resources.
 */
#pragma once
#include "../pe_image.h"
#include "Import.h"
#include "MenuItem.h"
#include "Resource.h"
#include "Section.h"
#include "TextResource.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Bounds-checked inspector for PE sections, imports and application resources.
 */
class PeImage {
    /**
     * @brief Data retained by this instance.
     */
    Bytes data_;
    /**
     * @brief Sections retained by this instance.
     */
    std::vector<Section> sections_;
    /**
     * @brief Optional retained by this instance.
     */
    std::size_t optional_ = 0;
    /**
     * @brief Returns word for this pe image.
     * @param p P supplied by the caller.
     * @return The word result.
     */
    std::uint16_t word(std::size_t p) const;
    /**
     * @brief Returns dword for this pe image.
     * @param p P supplied by the caller.
     * @return The dword result.
     */
    std::uint32_t dword(std::size_t p) const;
    /**
     * @brief Returns ascii for this pe image.
     * @param p P supplied by the caller.
     * @return The ascii result.
     */
    std::string ascii(std::size_t p) const;
    /**
     * @brief Returns offset for this pe image.
     * @param address Address supplied by the caller.
     * @return The offset result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::size_t offset(std::uint32_t address) const;

  public:
    /**
     * @brief Constructs bounds-checked inspector for pe sections, imports and application
     * resources.
     * @param data Input bytes or value data for the operation.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit PeImage(Bytes data);
    /**
     * @brief Returns entry point for this pe image.
     * @return The entry point result.
     */
    std::uint32_t entry_point() const;
    /**
     * @brief Returns read va for this pe image.
     * @param va Va supplied by the caller.
     * @param size Size of the input or requested range.
     * @return The read va result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    Bytes read_va(std::uint32_t va, std::size_t size) const;
    /**
     * @brief Returns resources for this pe image.
     * @return The resources result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::vector<Resource> resources() const;
    /**
     * @brief Returns imports for this pe image.
     * @return The imports result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::vector<Import> imports() const;
    /**
     * @brief Returns strings for this pe image.
     * @return The strings result.
     */
    std::vector<TextResource> strings() const;
    /**
     * @brief Returns the menu value.
     * @param bytes Serialized input bytes; the caller retains ownership.
     * @return The menu result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    static std::vector<MenuItem> menu(const Bytes &bytes);
};
} // namespace rnet
