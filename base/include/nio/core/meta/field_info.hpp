#pragma once

#include "nio/core/meta/constexpr_string.hpp"

namespace nio::core
{

template <size_t Index, ce_string Name>
struct field_info
{
    static constexpr auto index = Index;
    static constexpr auto name = Name;
};

}
