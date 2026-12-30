#include "nio/core/log/config.hpp"

#include "nio/core/sync/guarded.hpp"
#include "nio/core/system/env.hpp"

namespace nio::core::log
{

namespace
{
    guarded<std::string> file_mode { "a" };
    guarded<std::string> thread_file_path { "{}.thread_log" };
    guarded<std::string> unite_file_path { "unite.log" };
    guarded<std::string> syslog_ident_g { process_name() };
}

std::string get_file_mode()
{
    return *file_mode.lock();
}

std::string get_thread_file_path()
{
    return *thread_file_path.lock();
}

std::string get_unite_file_path()
{
    return *unite_file_path.lock();
}

std::string_view get_syslog_ident()
{
    thread_local std::string syslog_ident { *syslog_ident_g.lock() };
    return syslog_ident;
}

void set_file_mode(std::string mode)
{
    *file_mode.lock() = std::move(mode);
}

void set_thread_file_path(std::string path)
{
    *thread_file_path.lock() = std::move(path);
}

void set_unite_file_path(std::string path)
{
    *unite_file_path.lock() = std::move(path);
}

void set_syslog_ident(std::string ident)
{
    *syslog_ident_g.lock() = std::move(ident);
}

} // namespace nio::core::log
