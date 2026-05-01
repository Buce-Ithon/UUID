#pragma once

#include <cstdint>
#include <string>

namespace uuid {

/// RFC 4122 Section 4.1.2 — UUID layout (6 fields, 16 octets, network byte order).
/// Fields are kept public to match the RFC's own sample implementation and
/// to make the bit-packing algorithms in later phases directly readable.
class UUID {
public:
    uint32_t time_low;                // octets 0–3
    uint16_t time_mid;                // octets 4–5
    uint16_t time_hi_and_version;     // octets 6–7
    uint8_t  clock_seq_hi_and_reserved; // octet 8
    uint8_t  clock_seq_low;           // octet 9
    uint8_t  node[6];                 // octets 10–15

    /// Construct the nil UUID (all 128 bits zero) — RFC 4.1.7.
    UUID();

    /// Construct from individual fields.
    UUID(uint32_t timeLow, uint16_t timeMid, uint16_t timeHiAndVersion,
         uint8_t clockSeqHiAndReserved, uint8_t clockSeqLow,
         const uint8_t nodeId[6]);

    /// Format as standard string: "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx"
    std::string toString() const;

    /// Parse from standard string representation.  Throws std::invalid_argument on failure.
    static UUID fromString(const std::string& str);

    /// True when all 128 bits are zero (nil UUID — RFC 4.1.7).
    bool isNil() const;

    // ---- Variant & Version (RFC 4.1.1, 4.1.3) --------------------------------

    /// Set variant to RFC 4122 standard (10x).  Modifies bit 6-7 of octet 8.
    void setVariant();

    /// Set version number (1=time, 3=MD5, 4=random, 5=SHA-1).  Modifies bits 12-15 of octets 6-7.
    void setVersion(uint8_t version);

    /// Read version number from bits 12-15 of octets 6-7.
    uint8_t getVersion() const;

    // ---- byte-level -----------------------------------------------------------

    /// Raw 16-byte buffer (network byte order).
    void toBytes(uint8_t out[16]) const;
    static UUID fromBytes(const uint8_t data[16]);

    // Lexicographic comparison per RFC 4.1.2.
    bool operator==(const UUID& other) const;
    bool operator!=(const UUID& other) const;
    bool operator<(const UUID& other) const;
};

} // namespace uuid
