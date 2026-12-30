#pragma once

#include <ctime>
#include <string>
#include <string_view>

#include "nio/core/log/common.hpp"
#include "nio/core/meta/constexpr_string.hpp"

namespace nio::core::log
{

namespace sink
{
    void std_out(level lvl, std::string_view str) noexcept;
    void std_err(level lvl, std::string_view str) noexcept;
    void std_out_colored(level lvl, std::string_view str) noexcept;
    void std_err_colored(level lvl, std::string_view str) noexcept;

    void per_thread_file(level lvl, std::string_view str) noexcept;
    // NOTE: do not log once exit() runs the static destructors: the file is closed among them
    void unite_file(level lvl, std::string_view str) noexcept;

    void per_thread_file_with_flush(level lvl, std::string_view str) noexcept;
    void unite_file_with_flush(level lvl, std::string_view str) noexcept;

#ifdef __unix__
    /*
    The ident is get_syslog_ident(), independent of openlog()
    NOTE: does not wait: the message is dropped when the queue of the daemon is full
    */
    void syslog(level lvl, std::string_view str) noexcept;

    void syslog(std::string_view ident, level lvl, std::string_view str) noexcept;

    //   set_direct_sink_fn(sink::syslog<"my-daemon">);
    template <ce_string Name>
    void syslog(level lvl, std::string_view str) noexcept
    {
        syslog(Name.as_string_view(), lvl, str);
    }
#endif
}

namespace internal
{
    struct scoped_file;

    scoped_file &get_thread_file();
    scoped_file &get_unite_file();

#ifdef __unix__
    int level_to_syslog_priority(level lvl);

    // "Oct  1 23:58:38", as glibc's syslog() writes it
    void append_syslog_ts(std::string &out, std::time_t t);

    // "<prio>Oct 31 23:58:38 name[pid]: str", valid until the next packet of the thread
    std::string_view syslog_packet(int prio, std::time_t t, std::string_view ident, std::string_view str);
#endif
}

}
