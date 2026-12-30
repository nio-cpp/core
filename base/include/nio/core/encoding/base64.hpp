#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <span>
#include <string>
#include <string_view>

#include "nio/core/unreachable.hpp"

namespace nio::core
{

enum struct base64_errc
{
    invalid_length,
    invalid_padding,
    invalid_character,
};

inline std::string_view to_string(base64_errc ec) noexcept
{
#define CASE(X)          \
    case base64_errc::X: \
        return #X

    switch (ec) {
        CASE(invalid_length);
        CASE(invalid_padding);
        CASE(invalid_character);
    }

    core::unreachable();
}
#undef CASE

namespace details
{
    // https://www.rfc-editor.org/info/rfc4648/#section-4
    inline constexpr std::string_view base64_alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    inline constexpr char base64_padding = '=';
    inline constexpr std::size_t base64_group_chars = 4;
    inline constexpr std::size_t base64_max_padding = 2;

    inline constexpr std::array<std::int8_t, 256> base64_decode_table = [] {
        std::array<std::int8_t, 256> table {};
        table.fill(-1);
        for (std::size_t i = 0; i < base64_alphabet.size(); ++i)
            table[static_cast<unsigned char>(base64_alphabet[i])] = static_cast<std::int8_t>(i);
        return table;
    }();

    template <typename T>
    concept base64_output = requires(T& out, std::size_t size) {
        out.resize(size);
        { out.data() } -> std::same_as<char*>;
    };

    inline constexpr std::uint32_t base64_octet(std::byte b) noexcept
    {
        return static_cast<std::uint8_t>(b);
    }

    inline constexpr char base64_sextet(std::uint32_t group, int shift) noexcept
    {
        return base64_alphabet[(group >> shift) & 0x3F];
    }
}

inline constexpr void to_base64(
    std::span<const std::byte> bytes,
    details::base64_output auto& out)
{
    using namespace details;

    out.resize((bytes.size() + 2) / 3 * base64_group_chars);
    auto* dst = out.data();

    std::size_t i = 0;

    for (; bytes.size() - i >= 3; i += 3) {
        const std::uint32_t group = (base64_octet(bytes[i]) << 16) | (base64_octet(bytes[i + 1]) << 8) | base64_octet(bytes[i + 2]);

        *dst++ = base64_sextet(group, 18);
        *dst++ = base64_sextet(group, 12);
        *dst++ = base64_sextet(group, 6);
        *dst++ = base64_sextet(group, 0);
    }

    const std::size_t rest = bytes.size() - i;

    if (rest == 0)
        return;

    const std::uint32_t group = (base64_octet(bytes[i]) << 16) | (rest == 2 ? base64_octet(bytes[i + 1]) << 8 : 0);

    *dst++ = base64_sextet(group, 18);
    *dst++ = base64_sextet(group, 12);
    *dst++ = rest == 2
        ? base64_sextet(group, 6)
        : base64_padding;
    *dst++ = base64_padding;
}

inline constexpr std::expected<void, base64_errc> from_base64(
    std::string_view text,
    details::base64_output auto& out)
{
    using namespace details;
    const auto fail = [&out](base64_errc ec) {
        out.resize(0);
        return std::unexpected(ec);
    };

    std::size_t size = text.size() / base64_group_chars * 3;
    if (text.size() % base64_group_chars == 0) {
        if (text.ends_with(base64_padding))
            --size;
        if (text.ends_with("=="))
            --size;
    }
    out.resize(size);
    auto* dst = out.data();
    std::size_t written = 0;
    std::uint32_t group = 0;
    std::size_t filled = 0;
    std::size_t padded = 0;
    for (char c : text) {
        std::uint32_t value = 0;
        if (c == base64_padding) {
            if (++padded > base64_max_padding)
                return fail(base64_errc::invalid_padding);
        } else {
            if (padded != 0)
                return fail(base64_errc::invalid_padding);
            const std::int8_t decoded = base64_decode_table[static_cast<unsigned char>(c)];
            if (decoded < 0)
                return fail(base64_errc::invalid_character);
            value = static_cast<std::uint32_t>(decoded);
        }
        group = (group << 6) | value;
        if (++filled < base64_group_chars)
            continue;
        dst[written++] = static_cast<char>((group >> 16) & 0xFF);
        if (padded < 2)
            dst[written++] = static_cast<char>((group >> 8) & 0xFF);
        if (padded < 1)
            dst[written++] = static_cast<char>(group & 0xFF);
        group = 0;
        filled = 0;
    }
    if (filled != 0)
        return fail(base64_errc::invalid_length);
    return {};
}

inline constexpr std::expected<std::string, base64_errc>
from_base64(std::string_view text)
{
    std::string out;
    if (auto result = from_base64(text, out); !result)
        return std::unexpected(result.error());
    return out;
}

inline constexpr std::string to_base64(std::span<const std::byte> bytes)
{
    std::string out;
    to_base64(bytes, out);
    return out;
}

}

namespace std
{

template <>
struct formatter<nio::core::base64_errc> : formatter<std::string_view>
{
    inline auto format(nio::core::base64_errc ec, std::format_context& ctx) const -> decltype(ctx.out())
    {
        return formatter<std::string_view>::format(to_string(ec), ctx);
    }
};

}
