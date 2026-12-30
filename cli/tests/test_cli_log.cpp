#include <gtest/gtest.h>

#include "nio/core/cli/log.hpp"

using namespace clinok;
using nio::core::log::level;

namespace
{
template <typename T>
T parse(std::initializer_list<const char*> argv, errc& ec)
{
    args_t args(argv.begin(), argv.size());
    T out {};
    type_descriptor<T>::parse_option(args.begin(), args.end(), out, ec);
    return out;
}
}

TEST(CliLogLevel, ParsesAllKnownValues)
{
    errc ec = errc::ok;
    EXPECT_EQ(parse<level>({ "trace" }, ec), level::trace);
    EXPECT_EQ(parse<level>({ "debug" }, ec), level::debug);
    EXPECT_EQ(parse<level>({ "info" }, ec), level::info);
    EXPECT_EQ(parse<level>({ "warn" }, ec), level::warn);
    EXPECT_EQ(parse<level>({ "error" }, ec), level::error);
    EXPECT_EQ(parse<level>({ "fatal" }, ec), level::fatal);
    EXPECT_EQ(parse<level>({ "off" }, ec), level::_off);
    EXPECT_EQ(ec, errc::ok);
}

TEST(CliLogLevel, RejectsUnknownValue)
{
    errc ec = errc::ok;
    parse<level>({ "bogus" }, ec);
    EXPECT_EQ(ec, errc::invalid_argument);
}

TEST(CliLogLevel, RejectsMissingArgument)
{
    errc ec = errc::ok;
    parse<level>({}, ec);
    EXPECT_EQ(ec, errc::argument_missing);
}

TEST(CliLogLevel, PossibleValuesDescriptionListsAllValues)
{
    auto desc = type_descriptor<level>::possible_values_description();
    for (auto name : { "trace", "debug", "info", "warn", "error", "fatal", "off" }) {
        EXPECT_NE(desc.find(name), std::string::npos) << desc;
    }
}

TEST(CliLogSink, ParsesKnownValues)
{
    errc ec = errc::ok;
    EXPECT_EQ(parse<nio::core::log::direct_sink_fn>({ "stdout" }, ec), nio::core::log::sink::std_out);
    EXPECT_EQ(parse<nio::core::log::direct_sink_fn>({ "stdout-colored" }, ec), nio::core::log::sink::std_out_colored);
    EXPECT_EQ(ec, errc::ok);
}

TEST(CliLogSink, RejectsUnknownValue)
{
    errc ec = errc::ok;
    auto out = parse<nio::core::log::direct_sink_fn>({ "nope" }, ec);
    EXPECT_EQ(ec, errc::invalid_argument);
    EXPECT_EQ(out, nullptr);
}

TEST(CliLogSink, RejectsMissingArgument)
{
    errc ec = errc::ok;
    parse<nio::core::log::direct_sink_fn>({}, ec);
    EXPECT_EQ(ec, errc::argument_missing);
}
