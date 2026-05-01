#include "uuid/uuid_generate.h"
#include "uuid/uuid_v1.h"
#include "uuid/uuid_v3.h"
#include "uuid/uuid_v4.h"
#include "uuid/uuid_v5.h"

#include <stdexcept>

namespace uuid {

UUID generate(Version version)
{
    switch (version) {
    case Version::V1: return generateV1();
    case Version::V4: return generateV4();
    case Version::V3:
    case Version::V5:
        throw std::invalid_argument(
            "V3/V5 require namespace and name — use generate(version, nsid, name)");
    }
    throw std::invalid_argument("Unknown UUID version");
}

UUID generate(Version version, const UUID& nsid, const std::string& name)
{
    switch (version) {
    case Version::V3: return generateV3(nsid, name);
    case Version::V5: return generateV5(nsid, name);
    case Version::V1:
    case Version::V4:
        throw std::invalid_argument(
            "V1/V4 do not accept namespace/name — use generate(version)");
    }
    throw std::invalid_argument("Unknown UUID version");
}

} // namespace uuid
