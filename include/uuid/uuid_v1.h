#pragma once

#include "uuid/uuid.h"

namespace uuid {

/// Generate a Version 1 (time-based) UUID per RFC 4122 Section 4.2.
UUID generateV1();

} // namespace uuid
