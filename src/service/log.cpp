#include <atomic>
#include <cstdio>

#include <tau/port/detail/support.hpp>

namespace tau::port::log
{
namespace
{
std::atomic<sink> observer{};
} // namespace

void set_sink(sink callback) noexcept
{
    observer.store(callback);
}

void write(level severity, std::string_view message)
{
    if (auto notify = observer.load())
    {
        notify(severity, message);
    }
    else if (severity != level::debug)
    {
        std::fprintf(stderr, "%.*s\n", static_cast<int>(message.size()), message.data());
    }
}
} // namespace tau::port::log
