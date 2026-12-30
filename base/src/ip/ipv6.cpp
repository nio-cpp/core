#include "nio/core/ip/ipv6.hpp"

#include <array>
#include <charconv>
#include <cstring>
#include <string_view>

#include "nio/core/error.hpp"
#include "nio/core/ip/ipv4.hpp"

namespace nio::core
{

namespace
{
    std::optional<std::uint16_t> parse_group(std::string_view g) noexcept
    {
        if (g.empty() || g.size() > 4) {
            return std::nullopt;
        }
        std::uint16_t value {};
        auto [ptr, ec] = std::from_chars(g.data(), g.data() + g.size(), value, 16);
        if (ec != std::errc {} || ptr != g.data() + g.size()) {
            return std::nullopt;
        }
        return value;
    }

    // filling the 9th slot means too many groups
    struct group_list
    {
        std::array<std::string_view, 9> parts {};
        std::size_t count = 0;

        bool empty() const noexcept { return count == 0; }
        std::size_t size() const noexcept { return count; }
        std::string_view back() const noexcept { return parts[count - 1]; }
        void pop_back() noexcept { --count; }
        auto begin() const noexcept { return parts.begin(); }
        auto end() const noexcept { return parts.begin() + count; }
    };

    // an empty string has no parts, for the sides of "::1" and "1::"
    std::optional<group_list> split_colon(std::string_view s) noexcept
    {
        group_list result;
        if (s.empty()) {
            return result;
        }
        std::size_t pos = 0;
        while (result.count < result.parts.size()) {
            std::size_t colon = s.find(':', pos);
            if (colon == std::string_view::npos) {
                result.parts[result.count++] = s.substr(pos);
                return result;
            }
            result.parts[result.count++] = s.substr(pos, colon - pos);
            pos = colon + 1;
        }
        return std::nullopt; // a 9th group
    }
}

ipv6::ipv6(std::string_view text)
{
    std::optional<ipv6> parsed = parse(text);
    if (!parsed) {
        throw core::error("Can't parse `{}` to ipv6", text);
    }
    *this = *parsed;
}

std::optional<ipv6> ipv6::parse(std::string_view text) noexcept
{
    std::string_view s = text;
    if (s.empty()) {
        return std::nullopt;
    }

    std::string_view head_s = s;
    std::string_view tail_s;
    bool has_double_colon = false;
    if (std::size_t pos = s.find("::"); pos != std::string_view::npos) {
        if (s.find("::", pos + 1) != std::string_view::npos) {
            return std::nullopt; // more than one "::" is not allowed
        }
        has_double_colon = true;
        head_s = s.substr(0, pos);
        tail_s = s.substr(pos + 2);
    }

    std::optional<group_list> head_parsed = split_colon(head_s);
    if (!head_parsed) {
        return std::nullopt;
    }
    group_list head = *head_parsed;

    group_list tail;
    if (has_double_colon) {
        std::optional<group_list> tail_parsed = split_colon(tail_s);
        if (!tail_parsed) {
            return std::nullopt;
        }
        tail = *tail_parsed;
    }

    // "::ffff:192.0.2.128": an IPv4 tail takes two groups
    std::optional<ipv4> embedded_v4;
    group_list* v4_holder = nullptr;
    if (!tail.empty() && tail.back().find('.') != std::string_view::npos) {
        v4_holder = &tail;
    } else if (!has_double_colon && !head.empty() && head.back().find('.') != std::string_view::npos) {
        v4_holder = &head;
    }
    if (v4_holder) {
        embedded_v4 = ipv4::parse(v4_holder->back());
        if (!embedded_v4) {
            return std::nullopt;
        }
        v4_holder->pop_back();
    }

    std::size_t v4_groups = embedded_v4 ? 2 : 0;
    std::size_t head_groups = head.size();
    std::size_t tail_groups = tail.size() + v4_groups;

    constexpr std::size_t max_groups = 8;

    octets_t bytes {};
    std::size_t written = 0;
    auto write_group = [&](std::uint16_t v) -> bool {
        if (written >= max_groups) {
            return false;
        }
        bytes[written * 2] = static_cast<std::uint8_t>(v >> 8);
        bytes[written * 2 + 1] = static_cast<std::uint8_t>(v & 0xff);
        written++;
        return true;
    };

    if (has_double_colon) {
        if (head_groups + tail_groups > 7) {
            return std::nullopt; // "::" must compress at least one group
        }
        for (auto g : head) {
            auto v = parse_group(g);
            if (!v || !write_group(*v)) {
                return std::nullopt;
            }
        }
        written += 8 - head_groups - tail_groups; // the zero bytes are there already
        for (auto g : tail) {
            auto v = parse_group(g);
            if (!v || !write_group(*v)) {
                return std::nullopt;
            }
        }
    } else {
        if (head_groups + v4_groups != 8) {
            return std::nullopt;
        }
        for (auto g : head) {
            auto v = parse_group(g);
            if (!v || !write_group(*v)) {
                return std::nullopt;
            }
        }
    }

    if (embedded_v4) {
        if (written + 2 > max_groups) {
            return std::nullopt;
        }
        std::memcpy(bytes.data() + written * 2, &embedded_v4->value, 4);
        written += 2;
    }

    if (written != 8) {
        return std::nullopt;
    }

    return ipv6::from_bytes(bytes);
}

std::string ipv6::to_string() const
{
    std::array<std::uint16_t, 8> groups;
    for (std::size_t i = 0; i < 8; i++) {
        groups[i] = (static_cast<std::uint16_t>(octets[i * 2]) << 8) | octets[i * 2 + 1];
    }

    bool is_v4_mapped = groups[0] == 0 && groups[1] == 0 && groups[2] == 0 && groups[3] == 0 && groups[4] == 0
        && groups[5] == 0xffff;
    if (is_v4_mapped) {
        return std::format("::ffff:{}.{}.{}.{}", octets[12], octets[13], octets[14], octets[15]);
    }

    /*
    RFC 5952 4.2: https://www.rfc-editor.org/rfc/rfc5952#section-4.2
    "::" takes the longest run of zero groups, the first one on a tie, and never a single group
    */
    std::size_t best_start = 0;
    std::size_t best_len = 0;
    std::size_t cur_start = 0;
    std::size_t cur_len = 0;
    for (std::size_t i = 0; i < 8; i++) {
        if (groups[i] == 0) {
            if (cur_len == 0) {
                cur_start = i;
            }
            cur_len++;
            if (cur_len > best_len) {
                best_len = cur_len;
                best_start = cur_start;
            }
        } else {
            cur_len = 0;
        }
    }
    if (best_len < 2) {
        best_len = 0;
    }

    std::string out;
    for (std::size_t i = 0; i < 8;) {
        if (best_len > 0 && i == best_start) {
            out += "::";
            i += best_len;
            continue;
        }
        if (!out.empty() && out.back() != ':') {
            out += ':';
        }
        out += std::format("{:x}", groups[i]);
        i++;
    }
    return out;
}

}
