#include "uuid/uuid_hash.h"

#include <cstring>

namespace uuid {
namespace hash {

// ============================================================================
// MD5 (RFC 1321)
// ============================================================================

namespace {

inline uint32_t rotL(uint32_t x, unsigned s) { return (x << s) | (x >> (32 - s)); }

// RFC 1321 round operations — each updates the _first_ argument.
// The call order rotates which register receives the result: a, d, c, b, ...

#define MD5_FF(a_, b_, c_, d_, x_, s_, ac_) do { \
    (a_) += ((b_) & (c_)) | (~(b_) & (d_)); \
    (a_) += (x_) + (ac_); \
    (a_)  = rotL((a_), (s_)); \
    (a_) += (b_); \
} while(0)

#define MD5_GG(a_, b_, c_, d_, x_, s_, ac_) do { \
    (a_) += ((b_) & (d_)) | ((c_) & ~(d_)); \
    (a_) += (x_) + (ac_); \
    (a_)  = rotL((a_), (s_)); \
    (a_) += (b_); \
} while(0)

#define MD5_HH(a_, b_, c_, d_, x_, s_, ac_) do { \
    (a_) += (b_) ^ (c_) ^ (d_); \
    (a_) += (x_) + (ac_); \
    (a_)  = rotL((a_), (s_)); \
    (a_) += (b_); \
} while(0)

#define MD5_II(a_, b_, c_, d_, x_, s_, ac_) do { \
    (a_) += (c_) ^ ((b_) | ~(d_)); \
    (a_) += (x_) + (ac_); \
    (a_)  = rotL((a_), (s_)); \
    (a_) += (b_); \
} while(0)

void md5Block(uint32_t* state, const uint8_t block[64])
{
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];

    // Decode 64 bytes into 16 little-endian words
    uint32_t x[16];
    for (int i = 0; i < 16; ++i)
        x[i] = block[i * 4] | (block[i * 4 + 1] << 8)
             | (block[i * 4 + 2] << 16) | (block[i * 4 + 3] << 24);

    // Round 1
    MD5_FF(a, b, c, d, x[ 0],  7, 0xd76aa478);
    MD5_FF(d, a, b, c, x[ 1], 12, 0xe8c7b756);
    MD5_FF(c, d, a, b, x[ 2], 17, 0x242070db);
    MD5_FF(b, c, d, a, x[ 3], 22, 0xc1bdceee);
    MD5_FF(a, b, c, d, x[ 4],  7, 0xf57c0faf);
    MD5_FF(d, a, b, c, x[ 5], 12, 0x4787c62a);
    MD5_FF(c, d, a, b, x[ 6], 17, 0xa8304613);
    MD5_FF(b, c, d, a, x[ 7], 22, 0xfd469501);
    MD5_FF(a, b, c, d, x[ 8],  7, 0x698098d8);
    MD5_FF(d, a, b, c, x[ 9], 12, 0x8b44f7af);
    MD5_FF(c, d, a, b, x[10], 17, 0xffff5bb1);
    MD5_FF(b, c, d, a, x[11], 22, 0x895cd7be);
    MD5_FF(a, b, c, d, x[12],  7, 0x6b901122);
    MD5_FF(d, a, b, c, x[13], 12, 0xfd987193);
    MD5_FF(c, d, a, b, x[14], 17, 0xa679438e);
    MD5_FF(b, c, d, a, x[15], 22, 0x49b40821);

    // Round 2
    MD5_GG(a, b, c, d, x[ 1],  5, 0xf61e2562);
    MD5_GG(d, a, b, c, x[ 6],  9, 0xc040b340);
    MD5_GG(c, d, a, b, x[11], 14, 0x265e5a51);
    MD5_GG(b, c, d, a, x[ 0], 20, 0xe9b6c7aa);
    MD5_GG(a, b, c, d, x[ 5],  5, 0xd62f105d);
    MD5_GG(d, a, b, c, x[10],  9, 0x02441453);
    MD5_GG(c, d, a, b, x[15], 14, 0xd8a1e681);
    MD5_GG(b, c, d, a, x[ 4], 20, 0xe7d3fbc8);
    MD5_GG(a, b, c, d, x[ 9],  5, 0x21e1cde6);
    MD5_GG(d, a, b, c, x[14],  9, 0xc33707d6);
    MD5_GG(c, d, a, b, x[ 3], 14, 0xf4d50d87);
    MD5_GG(b, c, d, a, x[ 8], 20, 0x455a14ed);
    MD5_GG(a, b, c, d, x[13],  5, 0xa9e3e905);
    MD5_GG(d, a, b, c, x[ 2],  9, 0xfcefa3f8);
    MD5_GG(c, d, a, b, x[ 7], 14, 0x676f02d9);
    MD5_GG(b, c, d, a, x[12], 20, 0x8d2a4c8a);

    // Round 3
    MD5_HH(a, b, c, d, x[ 5],  4, 0xfffa3942);
    MD5_HH(d, a, b, c, x[ 8], 11, 0x8771f681);
    MD5_HH(c, d, a, b, x[11], 16, 0x6d9d6122);
    MD5_HH(b, c, d, a, x[14], 23, 0xfde5380c);
    MD5_HH(a, b, c, d, x[ 1],  4, 0xa4beea44);
    MD5_HH(d, a, b, c, x[ 4], 11, 0x4bdecfa9);
    MD5_HH(c, d, a, b, x[ 7], 16, 0xf6bb4b60);
    MD5_HH(b, c, d, a, x[10], 23, 0xbebfbc70);
    MD5_HH(a, b, c, d, x[13],  4, 0x289b7ec6);
    MD5_HH(d, a, b, c, x[ 0], 11, 0xeaa127fa);
    MD5_HH(c, d, a, b, x[ 3], 16, 0xd4ef3085);
    MD5_HH(b, c, d, a, x[ 6], 23, 0x04881d05);
    MD5_HH(a, b, c, d, x[ 9],  4, 0xd9d4d039);
    MD5_HH(d, a, b, c, x[12], 11, 0xe6db99e5);
    MD5_HH(c, d, a, b, x[15], 16, 0x1fa27cf8);
    MD5_HH(b, c, d, a, x[ 2], 23, 0xc4ac5665);

    // Round 4
    MD5_II(a, b, c, d, x[ 0],  6, 0xf4292244);
    MD5_II(d, a, b, c, x[ 7], 10, 0x432aff97);
    MD5_II(c, d, a, b, x[14], 15, 0xab9423a7);
    MD5_II(b, c, d, a, x[ 5], 21, 0xfc93a039);
    MD5_II(a, b, c, d, x[12],  6, 0x655b59c3);
    MD5_II(d, a, b, c, x[ 3], 10, 0x8f0ccc92);
    MD5_II(c, d, a, b, x[10], 15, 0xffeff47d);
    MD5_II(b, c, d, a, x[ 1], 21, 0x85845dd1);
    MD5_II(a, b, c, d, x[ 8],  6, 0x6fa87e4f);
    MD5_II(d, a, b, c, x[15], 10, 0xfe2ce6e0);
    MD5_II(c, d, a, b, x[ 6], 15, 0xa3014314);
    MD5_II(b, c, d, a, x[13], 21, 0x4e0811a1);
    MD5_II(a, b, c, d, x[ 4],  6, 0xf7537e82);
    MD5_II(d, a, b, c, x[11], 10, 0xbd3af235);
    MD5_II(c, d, a, b, x[ 2], 15, 0x2ad7d2bb);
    MD5_II(b, c, d, a, x[ 9], 21, 0xeb86d391);

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
}

#undef MD5_FF
#undef MD5_GG
#undef MD5_HH
#undef MD5_II

} // anonymous namespace

void MD5::init()
{
    a = 0x67452301; b = 0xefcdab89; c = 0x98badcfe; d = 0x10325476;
    bufLen = 0; totalLen = 0;
}

void MD5::update(const void* data, unsigned len)
{
    auto* src = static_cast<const uint8_t*>(data);
    totalLen += len;

    if (bufLen > 0) {
        unsigned fill = 64 - bufLen;
        if (len < fill) { std::memcpy(buf + bufLen, src, len); bufLen += len; return; }
        std::memcpy(buf + bufLen, src, fill);
        uint32_t st[4] = {a, b, c, d};
        md5Block(st, buf);
        a = st[0]; b = st[1]; c = st[2]; d = st[3];
        src += fill; len -= fill; bufLen = 0;
    }

    while (len >= 64) {
        uint32_t st[4] = {a, b, c, d};
        md5Block(st, src);
        a = st[0]; b = st[1]; c = st[2]; d = st[3];
        src += 64; len -= 64;
    }

    if (len > 0) { std::memcpy(buf, src, len); bufLen = len; }
}

void MD5::finish(uint8_t digest[16])
{
    // Padding
    buf[bufLen++] = 0x80;
    if (bufLen > 56) {
        while (bufLen < 64) buf[bufLen++] = 0;
        uint32_t st[4] = {a, b, c, d};
        md5Block(st, buf);
        a = st[0]; b = st[1]; c = st[2]; d = st[3];
        bufLen = 0;
    }
    while (bufLen < 56) buf[bufLen++] = 0;

    // Length in bits (little-endian)
    uint64_t bits = totalLen * 8;
    for (int i = 0; i < 8; ++i)
        buf[56 + i] = static_cast<uint8_t>(bits >> (i * 8));

    uint32_t st[4] = {a, b, c, d};
    md5Block(st, buf);
    a = st[0]; b = st[1]; c = st[2]; d = st[3];

    // MD5 output is little-endian: a→bytes[0..3], b→[4..7], c→[8..11], d→[12..15]
    for (int i = 0; i < 4; ++i) {
        digest[i * 4]     = static_cast<uint8_t>(st[i] & 0xFF);
        digest[i * 4 + 1] = static_cast<uint8_t>((st[i] >> 8) & 0xFF);
        digest[i * 4 + 2] = static_cast<uint8_t>((st[i] >> 16) & 0xFF);
        digest[i * 4 + 3] = static_cast<uint8_t>((st[i] >> 24) & 0xFF);
    }
}

// ============================================================================
// SHA-1 (FIPS 180-1)
// ============================================================================

namespace {

inline uint32_t sha1_rotL(uint32_t x, unsigned s) { return (x << s) | (x >> (32 - s)); }

void sha1Block(uint32_t h[5], const uint8_t block[64])
{
    uint32_t w[80];
    for (int i = 0; i < 16; ++i)
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
               (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
                static_cast<uint32_t>(block[i * 4 + 3]);
    for (int i = 16; i < 80; ++i)
        w[i] = sha1_rotL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];

    for (int i = 0; i < 80; ++i) {
        uint32_t f, k;
        if (i < 20)      { f = (b & c) | (~b & d);           k = 0x5A827999; }
        else if (i < 40) { f = b ^ c ^ d;                     k = 0x6ED9EBA1; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d);  k = 0x8F1BBCDC; }
        else             { f = b ^ c ^ d;                     k = 0xCA62C1D6; }

        uint32_t tmp = sha1_rotL(a, 5) + f + e + k + w[i];
        e = d; d = c; c = sha1_rotL(b, 30); b = a; a = tmp;
    }

    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
}

} // anonymous namespace

void SHA1::init()
{
    h[0] = 0x67452301; h[1] = 0xEFCDAB89; h[2] = 0x98BADCFE;
    h[3] = 0x10325476; h[4] = 0xC3D2E1F0;
    bufLen = 0; totalLen = 0;
}

void SHA1::update(const void* data, unsigned len)
{
    auto* src = static_cast<const uint8_t*>(data);
    totalLen += len;

    if (bufLen > 0) {
        unsigned fill = 64 - bufLen;
        if (len < fill) { std::memcpy(buf + bufLen, src, len); bufLen += len; return; }
        std::memcpy(buf + bufLen, src, fill);
        sha1Block(h, buf);
        src += fill; len -= fill; bufLen = 0;
    }

    while (len >= 64) {
        sha1Block(h, src);
        src += 64; len -= 64;
    }

    if (len > 0) { std::memcpy(buf, src, len); bufLen = len; }
}

void SHA1::finish(uint8_t digest[20])
{
    buf[bufLen++] = 0x80;
    if (bufLen > 56) {
        while (bufLen < 64) buf[bufLen++] = 0;
        sha1Block(h, buf);
        bufLen = 0;
    }
    while (bufLen < 56) buf[bufLen++] = 0;

    // Length in bits (big-endian)
    uint64_t bits = totalLen * 8;
    for (int i = 7; i >= 0; --i)
        buf[56 + (7 - i)] = static_cast<uint8_t>(bits >> (i * 8));

    sha1Block(h, buf);

    for (int i = 0; i < 5; ++i) {
        digest[i * 4]     = static_cast<uint8_t>((h[i] >> 24) & 0xFF);
        digest[i * 4 + 1] = static_cast<uint8_t>((h[i] >> 16) & 0xFF);
        digest[i * 4 + 2] = static_cast<uint8_t>((h[i] >> 8) & 0xFF);
        digest[i * 4 + 3] = static_cast<uint8_t>( h[i]       & 0xFF);
    }
}

// ============================================================================
// Shared name-based UUID formatter (RFC 4.3)
// ============================================================================

void formatNameBased(UUID& uuid, const uint8_t h[16], int version)
{
    // time_low  ← h[0..3] (network byte order → host)
    uuid.time_low =
        (static_cast<uint32_t>(h[0]) << 24) | (static_cast<uint32_t>(h[1]) << 16) |
        (static_cast<uint32_t>(h[2]) << 8)  |  static_cast<uint32_t>(h[3]);

    // time_mid  ← h[4..5]
    uuid.time_mid =
        (static_cast<uint16_t>(h[4]) << 8) | static_cast<uint16_t>(h[5]);

    // time_hi_and_version  ← h[6..7]  (low 12 bits) | version << 12
    uuid.time_hi_and_version =
        (static_cast<uint16_t>(h[6]) << 8) | static_cast<uint16_t>(h[7]);
    uuid.time_hi_and_version &= 0x0FFF;
    uuid.time_hi_and_version |= static_cast<uint16_t>(version) << 12;

    // clock_seq_hi_and_reserved  ← h[8]  (low 6 bits) | 0x80
    uuid.clock_seq_hi_and_reserved = h[8] & 0x3F;
    uuid.clock_seq_hi_and_reserved |= 0x80;

    // clock_seq_low  ← h[9]
    uuid.clock_seq_low = h[9];

    // node  ← h[10..15]
    for (int i = 0; i < 6; ++i)
        uuid.node[i] = h[10 + i];
}

} // namespace hash
} // namespace uuid
