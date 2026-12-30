#pragma once

#include <algorithm>
#include <compare>
#include <string>
#include <string_view>

namespace nio::core
{

inline char to_lower(char ch)
{
    if ('A' <= ch && ch <= 'Z')
        return ch + ('a' - 'A');
    return ch;
}

inline bool is_ascii_visible_literal(char c)
{
    return (c >= '!' && c <= '~');
}

inline bool icontains(std::string_view haystack, std::string_view needle)
{
    std::string h(haystack);
    std::string n(needle);
    std::transform(h.begin(), h.end(), h.begin(), to_lower);
    std::transform(n.begin(), n.end(), n.begin(), to_lower);
    return h.find(n) != std::string::npos;
}

inline std::strong_ordering icompare(std::string_view left, std::string_view right)
{
    std::size_t comparable_size = std::min(left.size(), right.size());
    for (std::size_t i = 0; i < comparable_size; i++) {
        char l = to_lower(left[i]);
        char r = to_lower(right[i]);
        if (l < r)
            return std::strong_ordering::less;
        if (l > r)
            return std::strong_ordering::greater;
    }
    return left.size() <=> right.size();
}

inline bool iequals(std::string_view left, std::string_view right)
{
    return icompare(left, right) == std::strong_ordering::equal;
}

struct iless
{
    bool operator()(std::string_view left, std::string_view right) const
    {
        return icompare(left, right) == std::strong_ordering::less;
    }
};

}
