/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "../../document/ArchiveReader.h"
#include "Writer.h"
#include "types.h"

namespace rnet::detail_document {
/**
 * @brief Returns the block value.
 * @param a A supplied by the caller.
 * @return The block result.
 */
Bytes block(ArchiveReader &a);
} // namespace rnet::detail_document
