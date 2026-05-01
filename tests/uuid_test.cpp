#include "uuid/uuid.h"
#include "uuid/uuid_generate.h"
#include "uuid/uuid_v1.h"
#include "uuid/uuid_v3.h"
#include "uuid/uuid_v4.h"
#include "uuid/uuid_v5.h"

#include <iostream>
#include <cassert>
#include <set>
#include <stdexcept>

int main()
{
    using namespace uuid;

    // ---- Nil UUID ----------------------------------------------------------
    UUID nil;
    assert(nil.isNil());
    assert(nil.toString() == "00000000-0000-0000-0000-000000000000");
    std::cout << "[PASS] Nil UUID: " << nil.toString() << std::endl;

    // ---- fromString / toString round-trip ----------------------------------
    const char* sample = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6";
    UUID u = UUID::fromString(sample);
    assert(u.toString() == sample);
    assert(!u.isNil());
    std::cout << "[PASS] fromString/toString: " << u.toString() << std::endl;

    // Verify fields parsed correctly
    assert(u.time_low == 0xf81d4fae);
    assert(u.time_mid == 0x7dec);
    assert(u.time_hi_and_version == 0x11d0);
    assert(u.clock_seq_hi_and_reserved == 0xa7);
    assert(u.clock_seq_low == 0x65);
    assert(u.node[0] == 0x00);
    assert(u.node[1] == 0xa0);
    assert(u.node[2] == 0xc9);
    assert(u.node[3] == 0x1e);
    assert(u.node[4] == 0x6b);
    assert(u.node[5] == 0xf6);
    std::cout << "[PASS] Field parsing verified" << std::endl;

    // ---- toBytes / fromBytes round-trip ------------------------------------
    uint8_t bytes[16];
    u.toBytes(bytes);
    UUID u2 = UUID::fromBytes(bytes);
    assert(u == u2);
    std::cout << "[PASS] toBytes/fromBytes round-trip: " << u2.toString() << std::endl;

    // ---- Equality / comparison ---------------------------------------------
    UUID a = UUID::fromString("6ba7b810-9dad-11d1-80b4-00c04fd430c8");
    UUID b = UUID::fromString("6ba7b811-9dad-11d1-80b4-00c04fd430c8");
    UUID c = UUID::fromString("6ba7b810-9dad-11d1-80b4-00c04fd430c8");

    assert(a == c);
    assert(a != b);
    assert(!(a == b));
    assert(a < b);  // time_low: 0x6ba7b810 < 0x6ba7b811
    assert(!(b < a));

    // Lexicographic: field-by-field ordering
    // Same time_low, different time_mid
    UUID d = UUID::fromString("6ba7b810-9dad-11d2-80b4-00c04fd430c8");
    assert(c < d);  // time_mid & time_hi_and_version both differ, time_hi_and_version 0x11d1 < 0x11d2
    std::cout << "[PASS] Comparison operators" << std::endl;

    // ---- Error handling ----------------------------------------------------
    try {
        UUID::fromString("not-a-uuid-at-all");
        assert(false && "Should have thrown");
    } catch (const std::invalid_argument&) {
        std::cout << "[PASS] Invalid string throws" << std::endl;
    }

    try {
        UUID::fromString("gggggggg-gggg-gggg-gggg-gggggggggggg");
        assert(false && "Should have thrown");
    } catch (const std::invalid_argument&) {
        std::cout << "[PASS] Non-hex string throws" << std::endl;
    }

    // ---- Uppercase parsing -------------------------------------------------
    UUID upper = UUID::fromString("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6");
    assert(upper == u);
    std::cout << "[PASS] Uppercase string parsed correctly" << std::endl;

    // ========================================================================
    // Phase 2 — Variant & Version bit operations (RFC 4.1.1, 4.1.3)
    // ========================================================================

    // ---- getVersion on sample (0x11d0 → version 1) --------------------------
    assert(u.getVersion() == 1);
    std::cout << "[PASS] getVersion() on sample returns 1" << std::endl;

    // ---- setVersion on nil UUID ---------------------------------------------
    UUID v4;
    v4.setVersion(4);
    assert(v4.getVersion() == 4);
    assert(v4.time_hi_and_version == 0x4000); // version 4 << 12, rest zero
    // Other fields still zero
    assert(v4.time_low == 0);
    assert(v4.time_mid == 0);
    std::cout << "[PASS] setVersion(4) on nil UUID" << std::endl;

    // ---- setVersion on non-nil UUID preserves lower 12 bits -----------------
    UUID v1 = UUID::fromString("f81d4fae-7dec-0000-0000-000000000000");
    // time_hi_and_version was 0x0000, now we set version 1
    v1.setVersion(1);
    assert(v1.getVersion() == 1);
    assert(v1.time_hi_and_version == 0x1000); // 0x0000 with version 1 → 0x1000
    std::cout << "[PASS] setVersion preserves lower 12 bits" << std::endl;

    // ---- setVersion won't overflow into upper bits --------------------------
    UUID v5;
    v5.setVersion(5);
    assert(v5.getVersion() == 5);
    assert((v5.time_hi_and_version & 0xF000) == 0x5000);
    std::cout << "[PASS] setVersion(5)" << std::endl;

    // ---- setVariant on nil UUID ---------------------------------------------
    UUID v;
    v.setVariant();
    assert(v.clock_seq_hi_and_reserved == 0x80); // bit7=1, bit6=0
    // Other bytes of clock seq untouched (low is still 0)
    assert(v.clock_seq_low == 0);
    std::cout << "[PASS] setVariant() on nil → cshar=0x80" << std::endl;

    // ---- setVariant preserves lower 6 bits ----------------------------------
    UUID vcustom;
    vcustom.clock_seq_hi_and_reserved = 0x3F; // all 6 low bits set
    vcustom.setVariant();
    // lower 6 bits preserved, bits 6-7 = 10 → 0xBF
    assert(vcustom.clock_seq_hi_and_reserved == 0xBF);
    std::cout << "[PASS] setVariant() preserves low 6 bits" << std::endl;

    // ---- setVariant only touches clock_seq_hi_and_reserved ------------------
    UUID vs;
    vs.time_low = 0xAAAAAAAA;
    vs.time_mid = 0xBBBB;
    vs.setVariant();
    assert(vs.time_low == 0xAAAAAAAA);  // untouched
    assert(vs.time_mid == 0xBBBB);      // untouched
    assert(vs.clock_seq_hi_and_reserved == 0x80); // modified
    std::cout << "[PASS] setVariant() only modifies octet 8" << std::endl;

    // ---- Combined setVariant + setVersion -----------------------------------
    UUID combo;
    combo.setVariant();
    combo.setVersion(4);
    assert(combo.getVersion() == 4);
    assert(combo.clock_seq_hi_and_reserved == 0x80);
    std::cout << "[PASS] Combined setVariant + setVersion(4)" << std::endl;

    // ---- All valid versions -------------------------------------------------
    for (uint8_t ver : {1, 3, 4, 5}) {
        UUID t;
        t.setVersion(ver);
        assert(t.getVersion() == ver);
    }
    std::cout << "[PASS] All versions (1,3,4,5) round-trip" << std::endl;

    // ---- Variant bit positions match RFC 4.1.1 table ------------------------
    // RFC 4122 variant = bit7=1, bit6=0. Verify by toBytes.
    UUID varbits;
    varbits.setVariant();
    uint8_t raw[16];
    varbits.toBytes(raw);
    assert((raw[8] & 0xC0) == 0x80); // bits 6-7 = 10
    std::cout << "[PASS] Variant bits in raw byte 8 match 10x pattern" << std::endl;

    // ========================================================================
    // Phase 3 — Version 4 Random UUID (RFC 4.4)
    // ========================================================================

    // ---- generateV4 returns version 4 --------------------------------------
    UUID r4 = uuid::generateV4();
    assert(r4.getVersion() == 4);
    std::cout << "[PASS] generateV4() version = 4" << std::endl;

    // ---- generateV4 has RFC 4122 variant -----------------------------------
    uint8_t r4raw[16];
    r4.toBytes(r4raw);
    assert((r4raw[8] & 0xC0) == 0x80); // 10x
    std::cout << "[PASS] generateV4() variant = 10x" << std::endl;

    // ---- generateV4 is not nil ---------------------------------------------
    assert(!r4.isNil());
    std::cout << "[PASS] generateV4() is not nil" << std::endl;

    // ---- generateV4 toString round-trip ------------------------------------
    std::string s = r4.toString();
    assert(s.size() == 36);
    assert(s[14] == '4'); // version digit in the 3rd group: xxxxxxxx-xxxx-4xxx-...
    UUID parsed = UUID::fromString(s);
    assert(parsed == r4);
    std::cout << "[PASS] generateV4() toString/fromString round-trip" << std::endl;

    // ---- generateV4 uniqueness (10 000 UUIDs — no duplicates) --------------
    {
        std::set<std::string> seen;
        int collisions = 0;
        for (int i = 0; i < 10000; ++i) {
            std::string suuid = uuid::generateV4().toString();
            if (!seen.insert(suuid).second)
                ++collisions;
        }
        assert(collisions == 0);
        assert(seen.size() == 10000);
        std::cout << "[PASS] generateV4() 10 000 unique UUIDs — no duplicates" << std::endl;
    }

    // ---- generateV4 version digit in expected position ---------------------
    // String:  xxxxxxxx-xxxx-Vxxx-...
    // Version 4 → position 14 is '4'
    {
        UUID x = uuid::generateV4();
        std::string xs = x.toString();
        assert(xs[14] == '4');
        std::cout << "[PASS] generateV4() string has '4' at position 14" << std::endl;
    }

    // ---- generateV4 variant field in expected position ---------------------
    // Octet 8 top bits = 10. In string, octet 8 → clock_seq_hi_and_reserved
    // = chars 19-20 (the first two hex of the 4-char block before the final dash).
    // The actual hex digit at pos 19 should be 8,9,a,b (since high bit is set, low bit cleared)
    {
        UUID x = uuid::generateV4();
        std::string xs = x.toString();
        char varc = xs[19]; // first hex of clock_seq_hi_and_reserved
        assert(varc == '8' || varc == '9' || varc == 'a' || varc == 'b' ||
               varc == 'A' || varc == 'B');
        std::cout << "[PASS] generateV4() variant hex digit in {8,9,a,b}" << std::endl;
    }

    // ========================================================================
    // Phase 4 — Version 1 Time-based UUID (RFC 4.2)
    // ========================================================================

    // ---- generateV1 returns version 1 --------------------------------------
    UUID t1 = uuid::generateV1();
    assert(t1.getVersion() == 1);
    std::cout << "[PASS] generateV1() version = 1" << std::endl;

    // ---- generateV1 has RFC 4122 variant -----------------------------------
    uint8_t t1raw[16];
    t1.toBytes(t1raw);
    assert((t1raw[8] & 0xC0) == 0x80);
    std::cout << "[PASS] generateV1() variant = 10x" << std::endl;

    // ---- generateV1 is not nil ---------------------------------------------
    assert(!t1.isNil());
    std::cout << "[PASS] generateV1() is not nil" << std::endl;

    // ---- generateV1 toString round-trip ------------------------------------
    std::string t1s = t1.toString();
    assert(t1s.size() == 36);
    assert(t1s[14] == '1');
    UUID t1parsed = UUID::fromString(t1s);
    assert(t1parsed == t1);
    std::cout << "[PASS] generateV1() toString/fromString round-trip" << std::endl;

    // ---- generateV1 successive calls produce different UUIDs ----------------
    UUID v1a = uuid::generateV1();
    UUID v1b = uuid::generateV1();
    assert(!(v1a == v1b));
    std::cout << "[PASS] generateV1() successive calls differ" << std::endl;

    // ---- generateV1 timestamps strictly increase over 100 calls ------------
    {
        auto extractTs = [](const UUID& u) -> uint64_t {
            return static_cast<uint64_t>(u.time_low)
                 | (static_cast<uint64_t>(u.time_mid) << 32)
                 | ((static_cast<uint64_t>(u.time_hi_and_version) & 0x0FFFu) << 48);
        };
        UUID prev = uuid::generateV1();
        bool increasing = true;
        for (int i = 0; i < 100; ++i) {
            UUID curr = uuid::generateV1();
            if (extractTs(curr) <= extractTs(prev)) {
                increasing = false;
                break;
            }
            prev = curr;
        }
        assert(increasing);
        std::cout << "[PASS] generateV1() timestamps strictly increase over 100 calls" << std::endl;
    }

    // ---- generateV1 node field is stable across calls -----------------------
    {
        UUID n1 = uuid::generateV1();
        UUID n2 = uuid::generateV1();
        bool sameNode = true;
        for (int i = 0; i < 6; ++i) {
            if (n1.node[i] != n2.node[i]) { sameNode = false; break; }
        }
        assert(sameNode);
        std::cout << "[PASS] generateV1() node ID stable across calls" << std::endl;
    }

    // ---- generateV1 node multicast bit is set -------------------------------
    assert(t1.node[0] & 0x01);
    std::cout << "[PASS] generateV1() node multicast bit set" << std::endl;

    // ---- generateV1 clock sequence in valid 14-bit range --------------------
    {
        uint16_t cs = ((t1.clock_seq_hi_and_reserved & 0x3Fu) << 8)
                     | t1.clock_seq_low;
        assert(cs < 0x4000);
        std::cout << "[PASS] generateV1() clock sequence in 14-bit range" << std::endl;
    }

    // ---- generateV1 bulk uniqueness (10 000 UUIDs) --------------------------
    {
        std::set<std::string> seen;
        for (int i = 0; i < 10000; ++i)
            seen.insert(uuid::generateV1().toString());
        assert(seen.size() == 10000);
        std::cout << "[PASS] generateV1() 10 000 unique UUIDs" << std::endl;
    }

    // ========================================================================
    // Phase 5 — Version 3 & 5 Name-based UUID (RFC 4.3)
    // ========================================================================

    // ---- Namespace constants round-trip -------------------------------------
    assert(uuid::NameSpace_DNS.toString() == "6ba7b810-9dad-11d1-80b4-00c04fd430c8");
    assert(uuid::NameSpace_URL.toString() == "6ba7b811-9dad-11d1-80b4-00c04fd430c8");
    assert(uuid::NameSpace_OID.toString() == "6ba7b812-9dad-11d1-80b4-00c04fd430c8");
    assert(uuid::NameSpace_X500.toString() == "6ba7b814-9dad-11d1-80b4-00c04fd430c8");
    std::cout << "[PASS] Namespace constants match RFC Appendix C" << std::endl;

    // ---- generateV3 returns version 3 ---------------------------------------
    UUID v3 = uuid::generateV3(uuid::NameSpace_DNS, "www.example.com");
    assert(v3.getVersion() == 3);
    std::cout << "[PASS] generateV3() version = 3" << std::endl;

    // ---- generateV3 has RFC 4122 variant ------------------------------------
    {
        uint8_t rb[16]; v3.toBytes(rb);
        assert((rb[8] & 0xC0) == 0x80);
        std::cout << "[PASS] generateV3() variant = 10x" << std::endl;
    }

    // ---- generateV3 is not nil ----------------------------------------------
    assert(!v3.isNil());
    std::cout << "[PASS] generateV3() is not nil" << std::endl;

    // ---- generateV3 toString round-trip -------------------------------------
    {
        std::string s = v3.toString();
        assert(s[14] == '3');
        assert(UUID::fromString(s) == v3);
        std::cout << "[PASS] generateV3() toString/fromString round-trip" << std::endl;
    }

    // ---- generateV5 returns version 5 ---------------------------------------
    UUID v5x = uuid::generateV5(uuid::NameSpace_DNS, "www.example.com");
    assert(v5x.getVersion() == 5);
    std::cout << "[PASS] generateV5() version = 5" << std::endl;

    // ---- generateV5 has RFC 4122 variant ------------------------------------
    {
        uint8_t rb[16]; v5x.toBytes(rb);
        assert((rb[8] & 0xC0) == 0x80);
        std::cout << "[PASS] generateV5() variant = 10x" << std::endl;
    }

    // ---- V3 and V5 produce different UUIDs for same input -------------------
    assert(!(v3 == v5x));
    std::cout << "[PASS] V3 != V5 for same (nsid, name)" << std::endl;

    // ---- Determinism: same inputs produce identical UUIDs -------------------
    UUID v3a = uuid::generateV3(uuid::NameSpace_DNS, "www.example.com");
    UUID v3b = uuid::generateV3(uuid::NameSpace_DNS, "www.example.com");
    assert(v3a == v3b);
    UUID v5a = uuid::generateV5(uuid::NameSpace_DNS, "www.example.com");
    UUID v5b = uuid::generateV5(uuid::NameSpace_DNS, "www.example.com");
    assert(v5a == v5b);
    std::cout << "[PASS] V3 and V5 deterministic: same input → same UUID" << std::endl;

    // ---- Different name → different UUID ------------------------------------
    UUID v3_foo = uuid::generateV3(uuid::NameSpace_DNS, "foo");
    UUID v3_bar = uuid::generateV3(uuid::NameSpace_DNS, "bar");
    assert(!(v3_foo == v3_bar));
    std::cout << "[PASS] V3: different names → different UUIDs" << std::endl;

    // ---- Different namespace → different UUID -------------------------------
    UUID v3_dns = uuid::generateV3(uuid::NameSpace_DNS, "test");
    UUID v3_url = uuid::generateV3(uuid::NameSpace_URL, "test");
    assert(!(v3_dns == v3_url));
    std::cout << "[PASS] V3: different namespaces → different UUIDs" << std::endl;

    // ---- V3 with DNS + "www.widgets.com" ----------------------------------
    // Verified against Python's uuid.uuid3(uuid.NAMESPACE_DNS, "www.widgets.com")
    {
        UUID sample = uuid::generateV3(uuid::NameSpace_DNS, "www.widgets.com");
        assert(sample.toString() == "3d813cbb-47fb-32ba-91df-831e1593ac29");
        std::cout << "[PASS] V3 deterministic match (verified against Python uuid3)" << std::endl;
    }

    // ---- Verify MD5 hashing: empty string vs one char -----------------------
    {
        UUID empty = uuid::generateV3(uuid::NameSpace_DNS, "");
        UUID oneCh = uuid::generateV3(uuid::NameSpace_DNS, "x");
        assert(!(empty == oneCh));
        std::cout << "[PASS] V3: '' != 'x' (MD5 padding differs)" << std::endl;
    }

    // ---- V5 with DNS + "www.widgets.com" ----------------------------------
    // Verified against Python's uuid.uuid5(uuid.NAMESPACE_DNS, "www.widgets.com")
    {
        UUID sample = uuid::generateV5(uuid::NameSpace_DNS, "www.widgets.com");
        assert(sample.toString() == "21f7f8de-8051-5b89-8680-0195ef798b6a");
        std::cout << "[PASS] V5 deterministic match (verified against Python uuid5)" << std::endl;
    }

    // ---- V5 with all four namespaces produces valid version-5 UUIDs ---------
    for (const auto* ns : {&uuid::NameSpace_DNS, &uuid::NameSpace_URL,
                           &uuid::NameSpace_OID, &uuid::NameSpace_X500}) {
        UUID u = uuid::generateV5(*ns, "hello");
        assert(u.getVersion() == 5);
    }
    std::cout << "[PASS] V5: all four namespaces produce version 5" << std::endl;

    // ========================================================================
    // Phase 6 — Unified API & integration
    // ========================================================================

    // ---- generate(Version::V1) ----------------------------------------------
    {
        UUID u = generate(Version::V1);
        assert(u.getVersion() == 1);
        assert(!u.isNil());
        std::cout << "[PASS] generate(Version::V1) works" << std::endl;
    }

    // ---- generate(Version::V4) ----------------------------------------------
    {
        UUID u = generate(Version::V4);
        assert(u.getVersion() == 4);
        assert(!u.isNil());
        std::cout << "[PASS] generate(Version::V4) works" << std::endl;
    }

    // ---- generate(Version::V3, ns, name) ------------------------------------
    {
        UUID u = generate(Version::V3, NameSpace_DNS, "example");
        assert(u.getVersion() == 3);
        // Must match direct call
        assert(u == generateV3(NameSpace_DNS, "example"));
        std::cout << "[PASS] generate(Version::V3, ns, name) works" << std::endl;
    }

    // ---- generate(Version::V5, ns, name) ------------------------------------
    {
        UUID u = generate(Version::V5, NameSpace_DNS, "example");
        assert(u.getVersion() == 5);
        assert(u == generateV5(NameSpace_DNS, "example"));
        std::cout << "[PASS] generate(Version::V5, ns, name) works" << std::endl;
    }

    // ---- generate(Version::V3) without args throws --------------------------
    try {
        generate(Version::V3);
        assert(false && "Should have thrown");
    } catch (const std::invalid_argument&) {
        std::cout << "[PASS] generate(V3) without args throws" << std::endl;
    }

    // ---- generate(Version::V1, ns, name) throws -----------------------------
    try {
        generate(Version::V1, NameSpace_DNS, "x");
        assert(false && "Should have thrown");
    } catch (const std::invalid_argument&) {
        std::cout << "[PASS] generate(V1, ns, name) throws" << std::endl;
    }

    // ---- Version enum values match RFC --------------------------------------
    static_assert(static_cast<uint8_t>(Version::V1) == 1);
    static_assert(static_cast<uint8_t>(Version::V3) == 3);
    static_assert(static_cast<uint8_t>(Version::V4) == 4);
    static_assert(static_cast<uint8_t>(Version::V5) == 5);
    std::cout << "[PASS] Version enum values match RFC" << std::endl;

    std::cout << "\nAll Phase 1–6 tests passed." << std::endl;
    return 0;
}
