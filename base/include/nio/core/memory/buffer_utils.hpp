#pragma once

#include <cstddef>

#include "nio/core/compat/anyany.hpp"

namespace nio::core
{

namespace buffer_methods
{

    anyany_method(size, (const& self) requires(self.size())->std::size_t);
    anyany_method(data, (&self) requires(self.data())->std::byte*);
    anyany_method(resize, (&self, std::size_t n) requires(self.resize(n))->void);

}

// A byte container of the caller, which the callee grows
using appendable_buffer_ref = aa::ref<buffer_methods::size, buffer_methods::data, buffer_methods::resize>;

}
