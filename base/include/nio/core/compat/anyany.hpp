#pragma once

#include <algorithm> // anyany uses std::max and does not include it itself, libc++ does not bring it in on its own
#include <new> // anyany uses std::launder and does not include it itself

// <windows.h> (objbase.h) defines `interface` as `struct`, and anyany uses that word as an identifier
#pragma push_macro("interface")
#undef interface
#include <anyany/anyany.hpp>
#include <anyany/anyany_macro.hpp>
#pragma pop_macro("interface")
