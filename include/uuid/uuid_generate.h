#pragma once

#include "uuid/uuid.h"

#include <string>

namespace uuid {

/// RFC 4122 UUID version identifiers.
enum class Version : uint8_t {
    V1 = 1,  ///< Time-based (RFC 4.2)
    V3 = 3,  ///< MD5 name-based (RFC 4.3)
    V4 = 4,  ///< Random (RFC 4.4)
    V5 = 5   ///< SHA-1 name-based (RFC 4.3)
};

/// Generate a UUID of the given version.
/// Versions 1 and 4 require no additional parameters.
/// Throws std::invalid_argument for V3/V5 (use the 3-argument overload).
UUID generate(Version version);

/// Generate a name-based UUID (version 3 or 5).
/// @param version  Must be Version::V3 or Version::V5.
/// @param nsid     Namespace UUID (e.g. NameSpace_DNS).
/// @param name     Name string to hash.
UUID generate(Version version, const UUID& nsid, const std::string& name);

} // namespace uuid
