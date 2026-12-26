#pragma once

#include <pace/runtime/io_context.hpp>
#include <pace/runtime/task.hpp>

#include <chrono>
#include <span>

#include <tau/port/config.hpp>

namespace tau::port::tunnel
{
class datagram_session
{
public:
    struct received
    {
        std::size_t size;
        target peer;
    };

    virtual ~datagram_session() = default;
    virtual pace::task<received> receive(std::span<std::byte>) = 0;
    virtual pace::task<void> send(const target&, std::span<const std::byte>) = 0;
    virtual void close() noexcept = 0;
    virtual pace::io_context& context() const noexcept = 0;
};

pace::task<void> pump_datagrams(datagram_session&, datagram_session&, std::chrono::milliseconds);
} // namespace tau::port::tunnel
