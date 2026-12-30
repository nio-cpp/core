#include <string>
#include <vector>

#include <nio/core/memory/intrusive_ref_counter.hpp>

#include <gtest/gtest.h>

using namespace nio;

namespace
{

struct counted : core::intrusive_ref_counter<counted>
{
    explicit counted(std::vector<std::string>& log)
        : log(log)
    {
    }

    ~counted() { log.push_back("deleted"); }

    std::vector<std::string>& log;
};

struct handled : core::intrusive_handle_counter<handled>
{
    explicit handled(std::vector<std::string>& log)
        : log(log)
    {
    }

    ~handled() { log.push_back("deleted"); }

    void on_last_handle() { log.push_back("last handle"); }

    std::vector<std::string>& log;
};

}

TEST(IntrusiveRefCounter, LastReferenceDeletes)
{
    std::vector<std::string> log;
    {
        auto a = core::make_intrusive<counted>(core::add_ref, log);
        auto b = a->intrusive_from_this();
        EXPECT_EQ(a->use_count(), 2u);
        a = nullptr;
        log.push_back("one left");
    }
    EXPECT_EQ(log, (std::vector<std::string> { "one left", "deleted" }));
}

TEST(IntrusiveHandleCounter, SelfKeepsMemoryAfterLastHandle)
{
    std::vector<std::string> log;
    handled::self_ptr self;
    {
        auto h1 = core::make_intrusive<handled>(core::add_ref, log);
        auto h2 = h1;
        self = h1->intrusive_from_this();
        h1 = nullptr;
        log.push_back("one handle left");
    }
    log.push_back("self left");
    self = nullptr;
    EXPECT_EQ(log, (std::vector<std::string> { "one handle left", "last handle", "self left", "deleted" }));
}

TEST(IntrusiveHandleCounter, LastHandleWithoutSelfDeletes)
{
    std::vector<std::string> log;
    {
        auto h = core::make_intrusive<handled>(core::add_ref, log);
    }
    EXPECT_EQ(log, (std::vector<std::string> { "last handle", "deleted" }));
}
