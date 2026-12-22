/**
 * @file access.h
 * @brief Access operations.
 */
#pragma once

namespace rnet {
/** @brief Supported states or choices for access level. */
enum class AccessLevel : unsigned { /** @brief Therapist state or value. */ Therapist = 0,
                                    /** @brief Dealer state or value. */ Dealer = 1,
                                    /** @brief Oem state or value. */ OEM = 2,
                                    /** @brief Factory state or value. */ Factory = 3 };

/**
 * @brief Returns the access level name value.
 * @param level Level supplied by the caller.
 * @return The access level name result.
 * @note Defined in the header because constant evaluation requires the definition.
 */
constexpr const char *access_level_name(AccessLevel level) {
    switch (level) {
    case AccessLevel::Therapist:
        return "Therapist";
    case AccessLevel::Dealer:
        return "Dealer";
    case AccessLevel::OEM:
        return "OEM";
    case AccessLevel::Factory:
        return "Factory";
    }
    return "Unknown";
}

/**
 * @brief Returns the access allows value.
 * @param required Required supplied by the caller.
 * @param selected Selected entry or mode.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 * @note Defined in the header because constant evaluation requires the definition.
 */
constexpr bool access_allows(unsigned required, AccessLevel selected) {
    return unsigned(selected) <= unsigned(AccessLevel::Factory) && required <= unsigned(selected);
}
} // namespace rnet
