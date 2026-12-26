#include <tau/port/detail/support.hpp>

#include <atomic>
#include <cstdio>

namespace tau::port::log
{
namespace
{
std::atomic<sink> observer{};
}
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
