/**
 * @file Import.h
 * @brief Imported dll name and its referenced symbols.
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Imported DLL name and its referenced symbols.
 */
struct Import {      /**
                      * @brief Dll retained by this instance.
                      */
    std::string dll; /**
                      * @brief Symbols retained by this instance.
                      */
    std::vector<std::string> symbols;
};
} // namespace rnet
