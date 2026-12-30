#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>
#include <type_traits>

namespace nio::core
{

struct to_byte_t
{
    constexpr std::byte operator()(char c) const noexcept
    {
        return static_cast<std::byte>(c);
    }

    friend constexpr std::byte operator|(char c, to_byte_t fn) noexcept
    {
        return fn(c);
    }
};
inline constexpr to_byte_t to_byte {};

struct to_char_t
{
    constexpr char operator()(std::byte b) const noexcept
    {
        return static_cast<char>(b);
    }

    friend constexpr char operator|(std::byte b, to_char_t fn) noexcept
    {
        return fn(b);
    }
};
inline constexpr to_char_t to_char {};

struct to_string_view_t
{
    std::string_view operator()(std::span<const std::byte> data) const noexcept
    {
        return { reinterpret_cast<const char*>(data.data()), data.size() };
    }

    friend std::string_view operator|(std::span<const std::byte> data, to_string_view_t fn) noexcept
    {
        return fn(data);
    }
};
inline constexpr to_string_view_t to_string_view {};

struct to_bytes_t
{
    std::span<const std::byte> operator()(std::string_view text) const noexcept
    {
        return std::as_bytes(std::span(text));
    }

    friend std::span<const std::byte> operator|(std::string_view text, to_bytes_t fn) noexcept
    {
        return fn(text);
    }
};
inline constexpr to_bytes_t to_bytes {};

template <typename T>
concept plain_value = std::is_trivially_copyable_v<T> && requires {
    typename std::bool_constant<((void) std::bit_cast<T>(std::array<std::byte, sizeof(T)> {}), true)>;
};

// A plain value from its bytes in the native order. The bytes are copied, so the span needs no alignment
template <plain_value T>
constexpr T load(std::span<const std::byte, sizeof(T)> in) noexcept
{
    std::array<std::byte, sizeof(T)> bytes;
    std::ranges::copy(in, bytes.begin());
    return std::bit_cast<T>(bytes);
}

// The bytes of a plain value in the native order
template <plain_value T>
constexpr void store(std::span<std::byte, sizeof(T)> out, const std::type_identity_t<T>& value) noexcept
{
    std::ranges::copy(std::bit_cast<std::array<std::byte, sizeof(T)>>(value), out.begin());
}

// The type is always given, it is never deduced from the value: `load_le<uint32_t>(bytes.first<4>())`,
// `store_be<uint64_t>(out.first<8>(), x)`
template <std::unsigned_integral T>
constexpr T load_le(std::span<const std::byte, sizeof(T)> in) noexcept
{
    const T value = load<T>(in);
    return std::endian::native == std::endian::little ? value : std::byteswap(value);
}

template <std::unsigned_integral T>
constexpr T load_be(std::span<const std::byte, sizeof(T)> in) noexcept
{
    const T value = load<T>(in);
    return std::endian::native == std::endian::big ? value : std::byteswap(value);
}

template <std::unsigned_integral T>
constexpr void store_le(std::span<std::byte, sizeof(T)> out, std::type_identity_t<T> value) noexcept
{
    store<T>(out, std::endian::native == std::endian::little ? value : std::byteswap(value));
}

template <std::unsigned_integral T>
constexpr void store_be(std::span<std::byte, sizeof(T)> out, std::type_identity_t<T> value) noexcept
{
    store<T>(out, std::endian::native == std::endian::big ? value : std::byteswap(value));
}

}
