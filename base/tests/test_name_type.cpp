#include "nio/core/meta/name_type.hpp"

using namespace nio::core;

namespace test_name_of_type
{

namespace level1
{
    struct A
    {
    };
}

namespace level1::level2
{
    struct B
    {
    };
}

namespace level1::level2::level3
{
    struct C
    {
    };
}

template <typename T>
struct Wrapper
{
};

template <typename T, typename U>
struct Pair
{
};

struct IntArray
{
    int data[5];
};
struct Ptr
{
    int* ptr;
};

static_assert(name_of_type_v<int> == "int");
static_assert(name_of_type_v<const int> == "const int");
static_assert(name_of_type_v<volatile int> == "volatile int");
static_assert(name_of_type_v<const volatile int> == "const volatile int");

static_assert(name_of_type_v<level1::A> == "test_name_of_type::level1::A");
static_assert(name_of_type_v<level1::level2::B> == "test_name_of_type::level1::level2::B");
static_assert(name_of_type_v<level1::level2::level3::C> == "test_name_of_type::level1::level2::level3::C");

static_assert(name_of_type_v<Wrapper<int>> == "test_name_of_type::Wrapper<int>");
static_assert(name_of_type_v<Wrapper<level1::A>> == "test_name_of_type::Wrapper<test_name_of_type::level1::A>");
static_assert(name_of_type_v<Pair<int, float>> == "test_name_of_type::Pair<int, float>");
static_assert(name_of_type_v<Pair<level1::A, level1::level2::B>> == "test_name_of_type::Pair<test_name_of_type::level1::A, test_name_of_type::level1::level2::B>");

static_assert(name_of_type_v<IntArray> == "test_name_of_type::IntArray");
static_assert(name_of_type_v<Ptr> == "test_name_of_type::Ptr");

#if defined(__clang__)
static_assert(name_of_type_v<int[5]> == "int[5]");
static_assert(name_of_type_v<int*> == "int *");
static_assert(name_of_type_v<int**> == "int **");
static_assert(name_of_type_v<int&> == "int &");
static_assert(name_of_type_v<const int*&> == "const int *&");

#elif defined(__GNUC__)
static_assert(name_of_type_v<int[5]> == "int [5]");
static_assert(name_of_type_v<int*> == "int*");
static_assert(name_of_type_v<int**> == "int**");
static_assert(name_of_type_v<int&> == "int&");
static_assert(name_of_type_v<const int*&> == "const int*&");
#endif

} // namespace test_name_of_type
