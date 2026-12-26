#pragma once

#include <format>
#include <string_view>
#include <utility>

#include <tau/net/normalize.hpp>
#include <tau/port/config.hpp>

namespace tau::port
{
namespace detail
{
using net::is_numeric_host;
using net::is_unspecified_host;

inline std::string format_target(const target& value)
{
    if (value.host.contains(':'))
    {
        return std::format("[{}]:{}", value.host, value.port);
    }
    return std::format("{}:{}", value.host, value.port);
}
} // namespace detail

namespace log
{
enum class level
{
    debug,
    info,
    warn
};
using sink = void (*)(level, std::string_view);
void set_sink(sink callback) noexcept;
void write(level severity, std::string_view message);

template <class... Args>
void debug(std::format_string<Args...> format, Args&&... args)
{
    write(level::debug, std::format(format, std::forward<Args>(args)...));
}

template <class... Args>
void info(std::format_string<Args...> format, Args&&... args)
{
    write(level::info, std::format(format, std::forward<Args>(args)...));
}

template <class... Args>
void warn(std::format_string<Args...> format, Args&&... args)
{
    write(level::warn, std::format(format, std::forward<Args>(args)...));
}
} // namespace log
} // namespace tau::port
