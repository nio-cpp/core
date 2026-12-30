#include <cstddef>
#include <cstdint>
#include <span>

#include <nio/core/memory/bytes.hpp>

namespace nio::core
{

namespace details
{

    struct sha1_encode_state
    {
        uint32_t h0, h1, h2, h3, h4;
    };

    inline uint32_t left_rotate(uint32_t value, uint32_t bits)
    {
        return (value << bits) | (value >> (32 - bits));
    }

    inline void process_block(sha1_encode_state& state, std::span<const std::byte> block)
    {
        uint32_t w[80];
        for (size_t i = 0; i < 16; ++i) {
            w[i] = core::load_be<uint32_t>(block.subspan(i * 4).first<4>());
        }
        for (size_t i = 16; i < 80; ++i) {
            w[i] = left_rotate(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }

        uint32_t a = state.h0;
        uint32_t b = state.h1;
        uint32_t c = state.h2;
        uint32_t d = state.h3;
        uint32_t e = state.h4;

        for (size_t i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }
            uint32_t temp = left_rotate(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = left_rotate(b, 30);
            b = a;
            a = temp;
        }

        state.h0 += a;
        state.h1 += b;
        state.h2 += c;
        state.h3 += d;
        state.h4 += e;
    }

    inline void sha1_get_digest(const sha1_encode_state& state, std::span<std::byte, 20> out)
    {
        core::store_be<uint32_t>(out.subspan<0, 4>(), state.h0);
        core::store_be<uint32_t>(out.subspan<4, 4>(), state.h1);
        core::store_be<uint32_t>(out.subspan<8, 4>(), state.h2);
        core::store_be<uint32_t>(out.subspan<12, 4>(), state.h3);
        core::store_be<uint32_t>(out.subspan<16, 4>(), state.h4);
    }
}

inline void sha1_encode(std::span<const std::byte> message, std::span<std::byte, 20> out)
{
    details::sha1_encode_state state {
        0x67452301,
        0xEFCDAB89,
        0x98BADCFE,
        0x10325476,
        0xC3D2E1F0
    };

    const uint64_t original_bit_len = message.size() * 8;

    std::byte buffer[128] = {};
    uint64_t total_len = message.size();

    size_t offset = 0;
    while (total_len - offset >= 64) {
        details::process_block(state, message.subspan(offset, 64));
        offset += 64;
    }

    size_t rem = total_len - offset;
    for (size_t i = 0; i < rem; ++i) {
        buffer[i] = message[offset + i];
    }

    buffer[rem] = std::byte { 0x80 };

    if (rem >= 56) {
        details::process_block(state, std::span(buffer, 64));
        for (size_t i = 0; i < 56; ++i) {
            buffer[i] = std::byte { 0 };
        }
    } else {
        for (size_t i = rem + 1; i < 56; ++i) {
            buffer[i] = std::byte { 0 };
        }
    }

    core::store_be<uint64_t>(std::span(buffer).subspan<56, 8>(), original_bit_len);
    details::process_block(state, std::span(buffer, 64));

    details::sha1_get_digest(state, out);
}

}
