#include "uuid/uuid.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace uuid {

// ---- construction -----------------------------------------------------------

UUID::UUID()
    : time_low(0)
    , time_mid(0)
    , time_hi_and_version(0)
    , clock_seq_hi_and_reserved(0)
    , clock_seq_low(0)
{
    std::memset(node, 0, sizeof node);
}

UUID::UUID(uint32_t tl, uint16_t tm, uint16_t thv,
           uint8_t cshar, uint8_t csl, const uint8_t n[6])
    : time_low(tl)
    , time_mid(tm)
    , time_hi_and_version(thv)
    , clock_seq_hi_and_reserved(cshar)
    , clock_seq_low(csl)
{
    std::memcpy(node, n, sizeof node);
}

// ---- serialization ----------------------------------------------------------

std::string UUID::toString() const
{
    char buf[37]; // 32 hex + 4 dashes + null
    std::snprintf(buf, sizeof buf,
                  "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                  time_low, time_mid, time_hi_and_version,
                  clock_seq_hi_and_reserved, clock_seq_low,
                  node[0], node[1], node[2], node[3], node[4], node[5]);
    return buf;
}

UUID UUID::fromString(const std::string& str)
{
    // Expected format:  "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx"
    // Length:            8 + 1+4 + 1+4 + 1+4 + 1+12 = 36
    if (str.size() != 36)
        throw std::invalid_argument("UUID string must be exactly 36 characters");

    // Validate dashes at positions 8, 13, 18, 23
    if (str[8] != '-' || str[13] != '-' || str[18] != '-' || str[23] != '-')
        throw std::invalid_argument("UUID string has malformed dashes");

    UUID u;

    auto hexVal = [](char c) -> unsigned {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        throw std::invalid_argument("UUID string contains non-hex character");
    };

    auto read2 = [&](size_t pos) -> uint8_t {
        return static_cast<uint8_t>((hexVal(str[pos]) << 4) | hexVal(str[pos + 1]));
    };
    auto read4 = [&](size_t pos) -> uint16_t {
        return static_cast<uint16_t>(
            (hexVal(str[pos]) << 12)  | (hexVal(str[pos + 1]) << 8) |
            (hexVal(str[pos + 2]) << 4) |  hexVal(str[pos + 3]));
    };
    auto read8 = [&](size_t pos) -> uint32_t {
        return (static_cast<uint32_t>(read4(pos)) << 16) | read4(pos + 4);
    };

    u.time_low     = read8(0);                      // 0..7
    u.time_mid     = read4(9);                      // 9..12
    u.time_hi_and_version = read4(14);              // 14..17
    u.clock_seq_hi_and_reserved = read2(19);        // 19..20
    u.clock_seq_low = read2(21);                    // 21..22
    for (int i = 0; i < 6; ++i)
        u.node[i] = read2(24 + i * 2);              // 24..35

    return u;
}

// ---- byte-level access ------------------------------------------------------

void UUID::toBytes(uint8_t out[16]) const
{
    auto write32 = [&](size_t off, uint32_t v) {
        out[off]     = static_cast<uint8_t>(v >> 24);
        out[off + 1] = static_cast<uint8_t>(v >> 16);
        out[off + 2] = static_cast<uint8_t>(v >> 8);
        out[off + 3] = static_cast<uint8_t>(v);
    };
    auto write16 = [&](size_t off, uint16_t v) {
        out[off]     = static_cast<uint8_t>(v >> 8);
        out[off + 1] = static_cast<uint8_t>(v);
    };

    write32(0, time_low);                          // octets 0–3
    write16(4, time_mid);                          // octets 4–5
    write16(6, time_hi_and_version);               // octets 6–7
    out[8] = clock_seq_hi_and_reserved;            // octet 8
    out[9] = clock_seq_low;                        // octet 9
    std::memcpy(out + 10, node, 6);                // octets 10–15
}

UUID UUID::fromBytes(const uint8_t data[16])
{
    auto read32 = [&](size_t off) -> uint32_t {
        return (static_cast<uint32_t>(data[off]) << 24) |
               (static_cast<uint32_t>(data[off + 1]) << 16) |
               (static_cast<uint32_t>(data[off + 2]) << 8) |
                static_cast<uint32_t>(data[off + 3]);
    };
    auto read16 = [&](size_t off) -> uint16_t {
        return (static_cast<uint16_t>(data[off]) << 8) |
                static_cast<uint16_t>(data[off + 1]);
    };

    UUID u;
    u.time_low     = read32(0);
    u.time_mid     = read16(4);
    u.time_hi_and_version = read16(6);
    u.clock_seq_hi_and_reserved = data[8];
    u.clock_seq_low = data[9];
    std::memcpy(u.node, data + 10, 6);
    return u;
}

// ---- variant & version (RFC 4.1.1, 4.1.3) -----------------------------------

void UUID::setVariant()
{
    // RFC 4122 variant = 10x  (bit 7=1, bit 6=0)
    clock_seq_hi_and_reserved &= 0x3F;   // clear bits 6-7
    clock_seq_hi_and_reserved |= 0x80;   // set bit 7
}

void UUID::setVersion(uint8_t version)
{
    // Version occupies bits 12-15 of time_hi_and_version
    time_hi_and_version &= 0x0FFF;                          // clear bits 12-15
    time_hi_and_version |= (static_cast<uint16_t>(version) << 12); // set version
}

uint8_t UUID::getVersion() const
{
    return static_cast<uint8_t>((time_hi_and_version >> 12) & 0x0F);
}

// ---- queries ----------------------------------------------------------------

bool UUID::isNil() const
{
    if (time_low != 0 || time_mid != 0 || time_hi_and_version != 0)
        return false;
    if (clock_seq_hi_and_reserved != 0 || clock_seq_low != 0)
        return false;
    for (int i = 0; i < 6; ++i)
        if (node[i] != 0)
            return false;
    return true;
}

// ---- comparison (lexicographic, RFC Section 4.1.2) -------------------------

bool UUID::operator==(const UUID& o) const
{
    if (time_low != o.time_low) return false;
    if (time_mid != o.time_mid) return false;
    if (time_hi_and_version != o.time_hi_and_version) return false;
    if (clock_seq_hi_and_reserved != o.clock_seq_hi_and_reserved) return false;
    if (clock_seq_low != o.clock_seq_low) return false;
    return std::memcmp(node, o.node, sizeof node) == 0;
}

bool UUID::operator!=(const UUID& o) const
{
    return !(*this == o);
}

bool UUID::operator<(const UUID& o) const
{
    // Compare fields in order of significance (RFC Section 4.1.2)
    if (time_low != o.time_low)
        return time_low < o.time_low;
    if (time_mid != o.time_mid)
        return time_mid < o.time_mid;
    if (time_hi_and_version != o.time_hi_and_version)
        return time_hi_and_version < o.time_hi_and_version;
    if (clock_seq_hi_and_reserved != o.clock_seq_hi_and_reserved)
        return clock_seq_hi_and_reserved < o.clock_seq_hi_and_reserved;
    if (clock_seq_low != o.clock_seq_low)
        return clock_seq_low < o.clock_seq_low;
    for (int i = 0; i < 6; ++i) {
        if (node[i] != o.node[i])
            return node[i] < o.node[i];
    }
    return false; // equal
}

} // namespace uuid
