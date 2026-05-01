#pragma once

#include "uuid/uuid.h"

#include <cstdint>

namespace uuid {
namespace hash {

// ---- MD5 (RFC 1321) ---------------------------------------------------------

struct MD5 {
    void init();
    void update(const void* data, unsigned len);
    void finish(uint8_t digest[16]);

private:
    uint32_t a = 0, b = 0, c = 0, d = 0;
    uint8_t  buf[64] = {};
    uint32_t bufLen = 0;
    uint64_t totalLen = 0;
};

// ---- SHA-1 (FIPS 180-1 / RFC 3174) ------------------------------------------

struct SHA1 {
    void init();
    void update(const void* data, unsigned len);
    void finish(uint8_t digest[20]);

private:
    uint32_t h[5] = {};
    uint8_t  buf[64] = {};
    uint32_t bufLen = 0;
    uint64_t totalLen = 0;
};

// ---- Internal — fill UUID fields from a 16-byte hash ------------------------

/// Populate \a uuid from \a hash and overlay \a version and variant bits.
/// Used by both V3 (MD5) and V5 (SHA-1) per RFC 4.3.
void formatNameBased(UUID& uuid, const uint8_t hash[16], int version);

} // namespace hash
} // namespace uuid
