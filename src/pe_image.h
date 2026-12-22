/**
 * @file pe_image.h
 * @brief Pe image operations.
 */
#pragma once

namespace rnet {
struct Resource;

struct MenuItem;

struct TextResource;

struct Import;

struct Section;

class PeImage;
} // namespace rnet

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/** @brief Bytes type used by this interface. */
using Bytes = std::vector<std::uint8_t>;
/**
 * @brief Reads file.
 * @param path Input or destination filesystem path.
 * @return The read file result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
Bytes read_file(const std::filesystem::path &path);

/**
 * @brief Returns the utf8 value.
 * @param text Input or display text.
 * @return The utf8 result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::string utf8(const std::u16string &text);
} // namespace rnet
