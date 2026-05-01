#include "uuid/uuid_v3.h"
#include "uuid/uuid_hash.h"

#include <cstring>

namespace uuid {

// ---- Predefined namespace IDs (RFC 4122 Appendix C) -------------------------

namespace {
const uint8_t dnsNode[6]  = {0x00, 0xc0, 0x4f, 0xd4, 0x30, 0xc8};
const uint8_t urlNode[6]  = {0x00, 0xc0, 0x4f, 0xd4, 0x30, 0xc8};
const uint8_t oidNode[6]  = {0x00, 0xc0, 0x4f, 0xd4, 0x30, 0xc8};
const uint8_t x500Node[6] = {0x00, 0xc0, 0x4f, 0xd4, 0x30, 0xc8};
} // anonymous namespace

// 6ba7b810-9dad-11d1-80b4-00c04fd430c8
const UUID NameSpace_DNS(0x6ba7b810, 0x9dad, 0x11d1, 0x80, 0xb4, dnsNode);

// 6ba7b811-9dad-11d1-80b4-00c04fd430c8
const UUID NameSpace_URL(0x6ba7b811, 0x9dad, 0x11d1, 0x80, 0xb4, urlNode);

// 6ba7b812-9dad-11d1-80b4-00c04fd430c8
const UUID NameSpace_OID(0x6ba7b812, 0x9dad, 0x11d1, 0x80, 0xb4, oidNode);

// 6ba7b814-9dad-11d1-80b4-00c04fd430c8
const UUID NameSpace_X500(0x6ba7b814, 0x9dad, 0x11d1, 0x80, 0xb4, x500Node);

// ---- Version 3 generator (MD5) ----------------------------------------------

UUID generateV3(const UUID& nsid, const std::string& name)
{
    // Serialise namespace UUID to network byte order (big-endian)
    uint8_t nsBytes[16];
    nsid.toBytes(nsBytes);

    // Compute MD5(nsid_bytes || name_bytes)
    hash::MD5 md5;
    md5.init();
    md5.update(nsBytes, sizeof nsBytes);
    md5.update(name.data(), static_cast<unsigned>(name.size()));
    uint8_t digest[16];
    md5.finish(digest);

    // Fill UUID fields from digest
    UUID uuid;
    hash::formatNameBased(uuid, digest, 3);
    return uuid;
}

} // namespace uuid
