/**
 * @file ParameterCatalog.h
 * @brief Decoded parameter definitions and storage mappings.
 */
#pragma once
#include "../pe_image.h"
#include "ParameterDefinition.h"
#include "PredefinedEditor.h"
#include "StorageMap.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

namespace rnet {
/**
 * @brief Decoded parameter definitions and storage mappings.
 */
class ParameterCatalog {
  public:
    /**
     * @brief Schema retained by this instance.
     */
    std::uint32_t schema = 0;
    /**
     * @brief Parameter offset retained by this instance.
     */
    std::size_t parameter_offset = 0,
                parameter_end /**< @brief Parameter end value or retained state. */ = 0;
    /**
     * @brief Parameters retained by this instance.
     */
    std::map<std::uint32_t, ParameterDefinition> parameters;
    /**
     * @brief Editors retained by this instance.
     */
    std::map<std::uint32_t, PredefinedEditor> editors;
    /**
     * @brief Storage maps retained by this instance.
     */
    std::map<std::uint64_t, StorageMap> storage_maps;
    /**
     * @brief File names retained by this instance.
     */
    std::map<std::uint32_t, std::u16string> file_names;
    /**
     * @brief Storage map offset retained by this instance.
     */
    std::size_t storage_map_offset = 0,
                storage_map_end /**< @brief Storage map end value or retained state. */ = 0;
    /**
     * @brief Reads parameter catalog.
     * @param plain Plain supplied by the caller.
     * @return The read result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    static ParameterCatalog read(const Bytes &plain);
    // OEM schema-33 mode observed in the original: file attribute bit 15 is
    // omitted for map lookup (00603020, DAT_006cda1c == 0). Raw IDs stay intact.
    /**
     * @brief Returns the storage id value.
     * @param id Protocol, parameter or resource identifier.
     * @return The storage id result.
     */
    static std::uint32_t storage_id(std::uint32_t id);
    /**
     * @brief Performs normalize access for parameter catalog.
     * @param level Level supplied by the caller.
     */
    void normalize_access(std::uint32_t level);
};
} // namespace rnet
