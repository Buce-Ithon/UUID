#pragma once

#include "uuid/uuid.h"

namespace uuid {

/// Generate a Version 4 UUID from random numbers (RFC 4122 Section 4.4).
UUID generateV4();

} // namespace uuid
