#include "nio/core/log/backend.hpp"

#include "nio/core/log/config.hpp"
#include "nio/core/log/scoped_file.hpp"

#ifdef __unix__
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <syslog.h>
#endif

#include <charconv>
#include <chrono>
#include <string>
#include <thread>

namespace nio::core::log
{
namespace
{
    // a single long line must not hold its memory in the thread for good
    void reuse_buffer(std::string& buf)
    {
        static constexpr std::size_t kept_capacity = 64 * 1024;
        if (buf.capacity() > kept_capacity)
            buf = std::string();
        buf.clear();
    }

#ifdef __unix__
    struct syslog_unix_socket
    {
        int fd = -1;

        syslog_unix_socket() = default;

        syslog_unix_socket(const syslog_unix_socket&) = delete;
        syslog_unix_socket& operator=(const syslog_unix_socket&) = delete;
        syslog_unix_socket(syslog_unix_socket&&) = delete;
        syslog_unix_socket& operator=(syslog_unix_socket&&) = delete;

        ~syslog_unix_socket()
        {
            reset();
        }

        bool ensure_connected()
        {
            if (fd >= 0)
                return true;

            int s = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
            if (s < 0)
                return false;

            sockaddr_un addr {};
            addr.sun_family = AF_UNIX;
            std::strncpy(addr.sun_path, "/dev/log", sizeof(addr.sun_path) - 1);

            if (::connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
                ::close(s);
                return false;
            }

            fd = s;
            return true;
        }

        void reset()
        {
            if (fd >= 0) {
                ::close(fd);
                fd = -1;
            }
        }
    };

    syslog_unix_socket& get_syslog_unix_socket()
    {
        thread_local syslog_unix_socket sock;
        return sock;
    }

    void append_int(std::string& out, long value)
    {
        std::array<char, 24> text;
        const auto res = std::to_chars(text.data(), text.data() + text.size(), value);
        out.append(text.data(), res.ptr);
    }

#endif
    // Valid until the next line of the thread
    std::string_view build_line(std::string_view color, level lvl, std::string_view str, std::string_view reset)
    {
        thread_local std::string line;
        reuse_buffer(line);

        line += color;
        internal::append_line_body(line, lvl, std::chrono::system_clock::now(), str);
        line += reset;
        line += '\n';
        return line;
    }

    std::string_view console_fmt_colored(level lvl, std::string_view str)
    {
        return build_line(internal::level_to_color(lvl), lvl, str, internal::reset_color);
    }

    std::string_view line_fmt(level lvl, std::string_view str)
    {
        return build_line("", lvl, str, "");
    }

    std::string thread_path()
    {
        std::stringstream ss;
        ss << std::this_thread::get_id();
        auto id = std::move(ss).str();
        return std::vformat(get_thread_file_path(), std::make_format_args(id));
    }
}

namespace internal
{
    scoped_file& get_thread_file()
    {
        thread_local scoped_file persistent_file(::fopen(thread_path().c_str(), get_file_mode().c_str()));
        return persistent_file;
    }

    // One FILE for the process: the lock of the FILE keeps the lines of threads whole
    scoped_file& get_unite_file()
    {
        static scoped_file persistent_file(::fopen(get_unite_file_path().c_str(), get_file_mode().c_str()));
        return persistent_file;
    }

#ifdef __unix__
    int level_to_syslog_priority(level lvl)
    {
        using enum level;
        switch (lvl) {
            case trace:
                return LOG_DEBUG;
            case debug:
                return LOG_DEBUG;
            case info:
                return LOG_INFO;
            case warn:
                return LOG_WARNING;
            case error:
                return LOG_ERR;
            case fatal:
                return LOG_CRIT;
            case level::_off:
                return LOG_ALERT;
        }
        std::terminate();
    }

    void append_syslog_ts(std::string& out, std::time_t t)
    {
        // "Sat Oct 31 23:58:38.000 2026 +0300" -> "Oct 31 23:58:38"
        static constexpr std::size_t from = sizeof("Sat ") - 1;
        static constexpr std::size_t size = sizeof("Oct 31 23:58:38") - 1;
        static constexpr std::size_t day = sizeof("Oct ") - 1;

        const std::string_view stamp = stamp_of_second(std::chrono::sys_seconds { std::chrono::seconds { t } });
        const std::size_t at = out.size();
        out += stamp.substr(from, size);
        if (out[at + day] == '0')
            out[at + day] = ' ';
    }

    /*
    The packet of glibc's syslog() to /dev/log, without HOSTNAME: with it rsyslog and journald fail to parse
    "TAG[PID]: " and identify the sender by its credentials instead of the ident.

    RFC 3164 4.1: https://www.rfc-editor.org/rfc/rfc3164#section-4.1
    the network format has HOSTNAME, the local datagram does not
    */
    std::string_view syslog_packet(int prio, std::time_t t, std::string_view ident, std::string_view str)
    {
        thread_local std::string packet;
        reuse_buffer(packet);

        packet += '<';
        append_int(packet, prio);
        packet += '>';
        append_syslog_ts(packet, t);
        packet += ' ';
        packet += ident;
        packet += '[';
        append_int(packet, ::getpid());
        packet += "]: ";
        packet += str;
        return packet;
    }
#endif
}

void sink::std_out_colored(level lvl, std::string_view str) noexcept
{
    std::string_view line = console_fmt_colored(lvl, str);
    fwrite(line.data(), line.size(), 1, stdout);
    fflush(stdout);
}

void sink::std_err_colored(level lvl, std::string_view str) noexcept
{
    std::string_view line = console_fmt_colored(lvl, str);
    fwrite(line.data(), line.size(), 1, stderr);
    fflush(stderr);
}

void sink::std_out(level lvl, std::string_view str) noexcept
{
    std::string_view line = line_fmt(lvl, str);
    fwrite(line.data(), line.size(), 1, stdout);
    fflush(stdout);
}

void sink::std_err(level lvl, std::string_view str) noexcept
{
    std::string_view line = line_fmt(lvl, str);
    fwrite(line.data(), line.size(), 1, stderr);
    fflush(stderr);
}

void sink::per_thread_file(level lvl, std::string_view str) noexcept
{
    std::string_view line = line_fmt(lvl, str);
    internal::get_thread_file().write(line);
}

void sink::unite_file(level lvl, std::string_view str) noexcept
{
    std::string_view line = line_fmt(lvl, str);
    internal::get_unite_file().write(line);
}

void sink::per_thread_file_with_flush(level lvl, std::string_view str) noexcept
{
    sink::per_thread_file(lvl, str);
    internal::get_thread_file().flush();
}

void sink::unite_file_with_flush(level lvl, std::string_view str) noexcept
{
    sink::unite_file(lvl, str);
    internal::get_unite_file().flush();
}

#ifdef __unix__

void sink::syslog(std::string_view ident, level lvl, std::string_view str) noexcept
{
    int prio = LOG_USER | internal::level_to_syslog_priority(lvl);
    std::string_view packet = internal::syslog_packet(prio, ::time(nullptr), ident, str);

    syslog_unix_socket& sock = get_syslog_unix_socket();

    for (int attempt = 0; attempt < 2; ++attempt) {
        if (!sock.ensure_connected())
            return;

        ssize_t n = ::send(sock.fd, packet.data(), packet.size(), MSG_NOSIGNAL);
        if (n >= 0)
            return;

        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;

        sock.reset();
    }
}

void sink::syslog(level lvl, std::string_view str) noexcept
{
    syslog(get_syslog_ident(), lvl, str);
}

#endif
}
