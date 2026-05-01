#include "uuid/uuid_v4.h"

#include <random>

namespace uuid {

namespace {

/// Return a thread-local Mersenne Twister seeded by std::random_device.
std::mt19937_64& rng()
{
    static thread_local std::mt19937_64 engine = []() {
        std::random_device rd;
        // Use multiple seed values from random_device to fill the 64-bit x 312 state
        std::seed_seq seq{rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd()};
        return std::mt19937_64(seq);
    }();
    return engine;
}

} // anonymous namespace

UUID generateV4()
{
    auto& eng = rng();
    UUID uuid;

    // time_low: 32 random bits
    uuid.time_low = static_cast<uint32_t>(eng() & 0xFFFFFFFFu);

    // time_mid: 16 random bits
    uuid.time_mid = static_cast<uint16_t>(eng() & 0xFFFFu);

    // time_hi_and_version: 16 random bits (version will be set below)
    uuid.time_hi_and_version = static_cast<uint16_t>(eng() & 0xFFFFu);

    // clock_seq_hi_and_reserved: 8 random bits (variant will be set below)
    uuid.clock_seq_hi_and_reserved = static_cast<uint8_t>(eng() & 0xFFu);

    // clock_seq_low: 8 random bits
    uuid.clock_seq_low = static_cast<uint8_t>(eng() & 0xFFu);

    // node: 48 random bits — fill as 16+16+16
    uint64_t n1 = eng() & 0xFFFFu;
    uint64_t n2 = eng() & 0xFFFFu;
    uint64_t n3 = eng() & 0xFFFFu;
    uint64_t nodeVal = (n1 << 32) | (n2 << 16) | n3;
    for (int i = 0; i < 6; ++i)
        uuid.node[5 - i] = static_cast<uint8_t>((nodeVal >> (i * 8)) & 0xFF);

    // Now overlay the RFC-mandated control bits
    uuid.setVersion(4);
    uuid.setVariant();

    return uuid;
}

} // namespace uuid
