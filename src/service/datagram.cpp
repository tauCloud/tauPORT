#include <pace/runtime/run.hpp>
#include <pace/runtime/task_group.hpp>

#include <cstddef>
#include <exception>
#include <memory>
#include <span>
#include <stdexcept>
#include <system_error>

#include <tau/port/detail/datagram.hpp>
#include <tau/port/detail/support.hpp>

namespace tau::port::tunnel
{
namespace
{
using clock = std::chrono::steady_clock;

/// The largest UDP payload over IPv4 or IPv6 without jumbograms.
constexpr std::size_t max_datagram = 65535;

struct pump_state
{
    datagram_session& client;
    datagram_session& remote;
    pace::task_group& group;
    clock::time_point last = clock::now();

    /// Closing wakes receives that ignore the task's token (the contract only promises close() does); cancelling
    /// the group wakes the idle timer.
    void stop() noexcept
    {
        client.close();
        remote.close();
        group.cancel();
    }
};

pace::task<void> forward(pump_state& state, datagram_session& from, datagram_session& to, std::string_view direction)
{
    // Each mapping has two outstanding receives. Avoid touching 128 KiB of
    // pages per mapping when only a short prefix is ever filled by receive().
    auto storage = std::make_unique_for_overwrite<std::byte[]>(max_datagram);
    const std::span<std::byte> buffer(storage.get(), max_datagram);
    try
    {
        while (true)
        {
            const auto datagram = co_await from.receive(buffer);
            if (datagram.size > buffer.size())
            {
                throw std::length_error("invalid datagram receive size");
            }
            state.last = clock::now();
            co_await to.send(datagram.peer, buffer.first(datagram.size));
        }
    }
    catch (const std::system_error& error)
    {
        if (error.code() != std::errc::operation_canceled && error.code() != std::errc::timed_out)
        {
            log::debug("udp {} ended: {}", direction, error.what());
        }
    }
    catch (const std::exception& error)
    {
        log::debug("udp {} ended: {}", direction, error.what());
    }
    state.stop();
}

pace::task<void> watch_idle(pump_state& state, std::chrono::milliseconds idle_timeout)
{
    while (true)
    {
        const auto due = state.last + idle_timeout;
        const auto now = clock::now();
        if (now >= due)
        {
            state.stop();
            co_return;
        }
        co_await pace::sleep_for(due - now);
    }
}

} // namespace

pace::task<void> pump_datagrams(
    datagram_session& client,
    datagram_session& remote,
    std::chrono::milliseconds idle_timeout
)
{
    if (idle_timeout <= std::chrono::milliseconds::zero())
    {
        throw std::invalid_argument("pump_datagrams: idle_timeout must be positive");
    }
    co_await pace::with_task_group(
        [&client, &remote, idle_timeout](pace::task_group& group) -> pace::task<void>
        {
            auto& state = group.own(pump_state{.client = client, .remote = remote, .group = group});
            (void)group.spawn(forward(state, client, remote, "client->remote"));
            (void)group.spawn(forward(state, remote, client, "remote->client"));
            (void)group.spawn(watch_idle(state, idle_timeout));
            co_return;
        }
    );
}

} // namespace tau::port::tunnel
