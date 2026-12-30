#include "nio/core/log/common.hpp"

namespace nio::core::log
{
namespace internal
{
    void append_line_body(std::string& out, level lvl, ts_t time, std::string_view str)
    {
        out += '[';
        append_ts(out, time);
        out += ']';
        const std::string_view pfx = prefix(lvl);
        out += pfx;
        if (pfx.size() < line_prefix_width)
            out.append(line_prefix_width - pfx.size(), ' ');
        out += ' ';
        out += str;
    }
}

void append_file_line(std::string& out, level lvl, ts_t time, std::string_view msg)
{
    internal::append_line_body(out, lvl, time, msg);
    out += '\n';
}

}
