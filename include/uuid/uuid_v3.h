#pragma once

#include "uuid/uuid.h"

#include <string>

namespace uuid {

/// Predefined namespace UUIDs (RFC 4122 Appendix C).
/// Use these as the \a nsid argument to generateV3() / generateV5().
extern const UUID NameSpace_DNS;   ///< Name string is a fully-qualified domain name
extern const UUID NameSpace_URL;   ///< Name string is a URL
extern const UUID NameSpace_OID;   ///< Name string is an ISO OID
extern const UUID NameSpace_X500;  ///< Name string is an X.500 DN (DER or text)

/// Generate a Version 3 (MD5) name-based UUID per RFC 4122 Section 4.3.
UUID generateV3(const UUID& nsid, const std::string& name);

} // namespace uuid
