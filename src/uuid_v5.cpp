#include "uuid/uuid_v5.h"
#include "uuid/uuid_hash.h"

#include <cstring>

namespace uuid {

UUID generateV5(const UUID& nsid, const std::string& name)
{
    // Serialise namespace UUID to network byte order (big-endian)
    uint8_t nsBytes[16];
    nsid.toBytes(nsBytes);

    // Compute SHA-1(nsid_bytes || name_bytes)
    hash::SHA1 sha1;
    sha1.init();
    sha1.update(nsBytes, sizeof nsBytes);
    sha1.update(name.data(), static_cast<unsigned>(name.size()));
    uint8_t digest[20];
    sha1.finish(digest);

    // Fill UUID fields from first 16 bytes of SHA-1 digest
    UUID uuid;
    hash::formatNameBased(uuid, digest, 5);
    return uuid;
}

} // namespace uuid
