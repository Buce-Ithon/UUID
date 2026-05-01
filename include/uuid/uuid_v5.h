#pragma once

#include "uuid/uuid.h"

#include <string>

namespace uuid {

/// Generate a Version 5 (SHA-1) name-based UUID per RFC 4122 Section 4.3.
/// SHA-1 is preferred over MD5 (V3) unless backward compatibility is required.
UUID generateV5(const UUID& nsid, const std::string& name);

} // namespace uuid
