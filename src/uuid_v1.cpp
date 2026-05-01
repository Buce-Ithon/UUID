#include "uuid/uuid_v1.h"

#include <chrono>
#include <cstring>
#include <random>

namespace uuid {
namespace {

// ---- UUID epoch constant -----------------------------------------------------

// Offset between UUID epoch (Oct 15, 1582) and Unix epoch (Jan 1, 1970)
// in 100-nanosecond intervals.  Value from RFC sample: 0x01B21DD213814000
constexpr uint64_t UUID_EPOCH_OFFSET = 0x01B21DD213814000ULL;

// Number of 100ns ticks per system "tick".  system_clock typically provides
// microsecond resolution on modern platforms (1 us = 10 × 100 ns).
constexpr unsigned UUIDS_PER_TICK = 10;

// ---- Persistent generator state (RFC 4.2.1) ----------------------------------

struct State {
    bool     initialized     = false;
    uint64_t last_timestamp  = 0;   // 60-bit, last issued UUID timestamp
    uint8_t  node_id[6]      = {0}; // 48-bit spatial identifier
    uint16_t clock_seq       = 0;   // 14-bit, randomised on init / clock rollback

    // High-resolution tick extension (RFC 4.2.1.2)
    uint64_t last_system_tick = 0;
    unsigned uuids_this_tick  = 0;
};

State& g_state() {
    static State s;
    return s;
}

// ---- System time to UUID timestamp -------------------------------------------

uint64_t getSystem100nsTicks()
{
    auto now = std::chrono::system_clock::now();
    auto dur = now.time_since_epoch();
    auto us  = std::chrono::duration_cast<std::chrono::microseconds>(dur).count();
    return static_cast<uint64_t>(us) * 10 + UUID_EPOCH_OFFSET;
}

// ---- Node ID generation (RFC 4.5) --------------------------------------------

void generateNodeId(uint8_t node[6])
{
    std::random_device rd;
    std::mt19937_64 eng(rd());

    uint64_t r = eng();
    for (int i = 0; i < 6; ++i)
        node[i] = static_cast<uint8_t>(r >> (i * 8));

    // Set multicast bit (LSB of first octet) — guarantees no conflict
    // with real IEEE 802 MAC addresses (RFC 4.5 paragraph 3).
    node[0] |= 0x01;
}

// ---- Clock sequence initialisation (RFC 4.1.5) -------------------------------

uint16_t randomClockSeq()
{
    std::random_device rd;
    std::mt19937_64 eng(rd());
    return static_cast<uint16_t>(eng() & 0x3FFF); // 14 bits
}

} // anonymous namespace

// ---- public API --------------------------------------------------------------

UUID generateV1()
{
    auto& s = g_state();

    // 1.  Read current system time in 100ns ticks since UUID epoch
    uint64_t system_tick = getSystem100nsTicks();

    // 2.  One-time node-id generation (stable for process lifetime)
    if (!s.initialized)
        generateNodeId(s.node_id);

    // 3.  One-time clock sequence initialisation (RFC 4.1.5 MUST be random)
    if (!s.initialized) {
        s.clock_seq  = randomClockSeq();
        s.initialized = true;
    }

    // 4.  Assemble candidate timestamp (RFC 4.2.1.2)
    //     Without a guaranteed 100ns-resolution clock, we emulate finer
    //     granularity by counting within the same system tick.
    if (system_tick != s.last_system_tick) {
        s.uuids_this_tick  = 0;
        s.last_system_tick = system_tick;
    } else if (s.uuids_this_tick < UUIDS_PER_TICK) {
        ++s.uuids_this_tick;
    }
    // (If this tick is exhausted we just stick with system_tick + max count;
    //  the monotonicity guard below handles duplicates.)

    uint64_t timestamp = system_tick + s.uuids_this_tick;

    // 5.  Monotonicity guard & clock rollback detection (RFC 4.1.5)
    if (timestamp <= s.last_timestamp) {
        // If clock stepped backwards, bump the clock sequence.
        // (Once per rollback event — consecutive calls after rollback
        //  will see increasing timestamps from last_timestamp + 1.)
        if (timestamp < s.last_timestamp)
            s.clock_seq = (s.clock_seq + 1) & 0x3FFF;
        timestamp = s.last_timestamp + 1;
    }

    s.last_timestamp = timestamp;

    // 6.  Format the UUID fields (RFC 4.2.2)
    UUID uuid;

    // time_low  ← timestamp bits 0..31
    uuid.time_low = static_cast<uint32_t>(timestamp & 0xFFFFFFFFu);

    // time_mid  ← timestamp bits 32..47
    uuid.time_mid = static_cast<uint16_t>((timestamp >> 32) & 0xFFFFu);

    // time_hi_and_version  ← timestamp bits 48..59  |  version (1) << 12
    uuid.time_hi_and_version =
        static_cast<uint16_t>(((timestamp >> 48) & 0x0FFFu) | 0x1000u);

    // clock_seq_low  ← clock_seq bits 0..7
    uuid.clock_seq_low = static_cast<uint8_t>(s.clock_seq & 0xFFu);

    // clock_seq_hi_and_reserved  ← clock_seq bits 8..13  |  variant (10x)
    uuid.clock_seq_hi_and_reserved =
        static_cast<uint8_t>(((s.clock_seq >> 8) & 0x3Fu) | 0x80u);

    // node  ← 48-bit node identifier
    std::memcpy(uuid.node, s.node_id, sizeof uuid.node);

    return uuid;
}

} // namespace uuid
