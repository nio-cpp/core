#include <cstdlib>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "nio/core/error.hpp"
#include "nio/core/system/env.hpp"

using namespace nio;

namespace
{

constexpr const char* variable = "NIO_COMMON_TEST_ENV";

void set_variable(const char* value)
{
#ifdef _WIN32
    ::_putenv_s(variable, value);
#else
    ::setenv(variable, value, 1);
#endif
}

void unset_variable()
{
#ifdef _WIN32
    ::_putenv_s(variable, ""); // an empty value removes the variable on Windows
#else
    ::unsetenv(variable);
#endif
}

}

TEST(Env, FindEnvReturnsValue)
{
    set_variable("value");
    EXPECT_EQ(core::find_env(variable), std::optional<std::string>("value"));
    unset_variable();
}

TEST(Env, FindEnvWithEmptyValueIsNullopt)
{
    set_variable("");
    EXPECT_EQ(core::find_env(variable), std::nullopt);
    unset_variable();
}

TEST(Env, FindEnvWithoutVariableIsNullopt)
{
    unset_variable();
    EXPECT_EQ(core::find_env(variable), std::nullopt);
}

TEST(Env, GetEnvWithoutVariableThrows)
{
    unset_variable();
    EXPECT_THROW(core::get_env(variable), core::error);
}

TEST(Env, GetEnvWithEmptyValueThrows)
{
    set_variable("");
    EXPECT_THROW(core::get_env(variable), core::error);
    unset_variable();
}

TEST(env, process_name_is_the_executable)
{
    const std::string name = nio::core::process_name();

    EXPECT_FALSE(name.empty());
    EXPECT_EQ(name.find_first_of("/\\"), std::string::npos);
    EXPECT_FALSE(name.ends_with(".exe"));
}
