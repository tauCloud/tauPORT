#include <pace/runtime.hpp>
#ifdef TAUPORT_SERVER
#include "site_export.hpp"
#endif

#include <glaze/toml.hpp>
#include <tau/port/runtime.hpp>
#ifdef TAUPORT_TIDE
#include <tau/proxy/anytls/client.hpp>
#endif

#include <filesystem>
#include <fstream>
#include <print>
#include <stdexcept>

namespace port_cli
{
using namespace tau::port;
namespace fs = std::filesystem;
#ifdef TAUPORT_SERVER
constexpr bool server = true;
#else
constexpr bool server = false;
#endif

#ifdef TAUPORT_TIDE
struct upstream
{
    std::string server;
    std::string server_name;
    std::string password_file;
    std::string ca_file;
};

// PACE takes a movable stream by value. Keep the TIDE owner alive through both half-closes.
struct channel
{
    std::unique_ptr<tau::transfer::stream> stream;

    auto read_some(std::span<std::byte> bytes)
    {
        return stream->read_some(bytes);
    }

    auto write_all(std::span<const std::byte> bytes)
    {
        return stream->write_all(bytes);
    }

    auto shutdown_write()
    {
        return stream->shutdown_write();
    }

    void close() noexcept
    {
        stream->close();
    }

    pace::io_context& context() const noexcept
    {
        return stream->context();
    }
};
#endif

struct document
{
    configuration::identity node;
    std::optional<std::vector<tunnel_config>> tunnel;
#ifdef TAUPORT_TIDE
    std::optional<upstream> anytls;
#endif
};

std::string read(const fs::path& file)
{
    std::ifstream in(file, std::ios::binary);
    if (!in)
    {
        throw std::runtime_error("cannot open " + file.string());
    }
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

struct generation
{
    configuration settings;
    tunnel::connector connect;
#ifdef TAUPORT_SERVER
    site_exports exports;
#endif
};

generation load(const fs::path& path, pace::io_context& io, const generation* current = nullptr)
{
    document raw;
    const auto text = read(path);
    if (auto error = glz::read_toml(raw, text))
    {
        throw std::runtime_error(glz::format_error(error, text));
    }
    if (!raw.tunnel || raw.tunnel->empty())
    {
        throw std::invalid_argument("expected [[tunnel]]");
    }
    auto resolve = [&](std::string& file)
    {
        if (!file.empty())
        {
            file = (path.parent_path() / file).string();
        }
    };
    for (auto& item : *raw.tunnel)
    {
        if (server ? item.role != "server" : (item.role != "client" && item.role != "visitor"))
        {
            throw std::invalid_argument("tunnel role does not match this executable");
        }
        resolve(item.token_file);
        resolve(item.secret_file);
        resolve(item.ca_file);
        resolve(item.certificate_path);
        resolve(item.key_path);
        if (item.export_file)
        {
            resolve(*item.export_file);
        }
        if (item.export_key_file)
        {
            resolve(*item.export_key_file);
        }
    }
    generation next;
    next.settings = {std::move(raw.node), std::move(raw.tunnel)};
#ifdef TAUPORT_SERVER
    next.exports.prepare(next.settings, current ? &current->exports : nullptr);
#else
    (void)current;
#endif
    std::vector<problem> errors;
    check_tunnels(next.settings, errors);
    if (!errors.empty())
    {
        throw std::invalid_argument(errors.front().path + " " + errors.front().message);
    }
#ifdef TAUPORT_TIDE
    if (raw.anytls)
    {
        for (const auto& item : *next.settings.tunnel)
        {
            if (item.protocol != "tauedge" || item.network != "tcp")
            {
                throw std::invalid_argument("AnyTLS handoff requires native TCP");
            }
        }
        auto& proxy = *raw.anytls;
        auto endpoint = tau::net::parse_destination(proxy.server);
        if (!endpoint || !endpoint->port)
        {
            throw std::invalid_argument("invalid AnyTLS server");
        }
        resolve(proxy.password_file);
        resolve(proxy.ca_file);
        tau::proxy::anytls::client_options options;
        options.password = read(proxy.password_file);
        while (!options.password.empty() && (options.password.back() == '\n' || options.password.back() == '\r'))
        {
            options.password.pop_back();
        }
        if (options.password.empty())
        {
            throw std::invalid_argument("empty AnyTLS password");
        }
        options.server = *endpoint;
        options.tls.server_name = proxy.server_name;
        if (!proxy.ca_file.empty())
        {
            pace::tls::load_verify_file(options.tls.config, proxy.ca_file);
        }
        auto client = std::make_shared<tau::proxy::anytls::client>(io, std::move(options));
        next.connect = [client](const target& local) -> pace::task<pace::any_stream>
        {
            auto address = tau::net::parse_destination(local.host);
            if (!address)
            {
                throw std::invalid_argument("invalid origin");
            }
            address->port = local.port;
            co_return pace::any_stream(channel{co_await client->connect(*address)});
        };
    }
#else
    (void)io;
#endif
    return next;
}

#ifdef TAUPORT_SERVER
pace::task<void> heartbeat(generation& current, const tunnel_table& active)
{
    for (;;)
    {
        co_await pace::sleep_for(std::chrono::milliseconds(200));
        current.exports.refresh(active);
    }
}
#endif
} // namespace port_cli

int main(int argc, char** argv)
{
    using namespace port_cli;
    if (argc == 2 && std::string_view(argv[1]) == "--version")
    {
        std::println("tauport-{} 0.1.0-alpha.3", server ? "server" : "client");
        return 0;
    }
    if (argc != 4 || std::string_view(argv[2]) != "-c"
        || (std::string_view(argv[1]) != "run" && std::string_view(argv[1]) != "check"))
    {
        std::println(stderr, "usage: tauport-{} run|check -c config.toml", server ? "server" : "client");
        return 2;
    }
    try
    {
        pace::run(
            [&](pace::io_context& io) -> pace::task<void>
            {
                const auto path = fs::absolute(argv[3]);
                auto current = load(path, io);
                if (std::string_view(argv[1]) == "check")
                {
                    co_return;
                }
                using signal = pace::process_signal;
                pace::signal_set signals(io, {signal::interrupt, signal::terminate, signal::hangup});
                tunnel_table active;
                co_await pace::with_task_group(
                    [&](pace::task_group& group) -> pace::task<void>
                    {
                        activate_tunnels(
                            active,
                            prepare_tunnels(current.settings, {}, nullptr, current.connect),
                            group
                        );
#ifdef TAUPORT_SERVER
                        bool publishing = false;
                        const auto publish = [&]
                        {
                            current.exports.refresh(active);
                            if (!publishing && !current.exports.empty())
                            {
                                (void)group.spawn(heartbeat(current, active));
                                publishing = true;
                            }
                        };
                        publish();
#endif
                        while (co_await signals.wait() == signal::hangup)
                        {
                            try
                            {
                                auto next = load(path, io, &current);
                                auto update = prepare_tunnels(
                                    next.settings,
                                    active,
                                    current.connect ? nullptr : &current.settings,
                                    next.connect
                                );
                                activate_tunnels(active, std::move(update), group);
#ifdef TAUPORT_SERVER
                                current.exports.retire(&next.exports);
#endif
                                current = std::move(next);
#ifdef TAUPORT_SERVER
                                publish();
#endif
                            }
                            catch (const std::exception& error)
                            {
                                std::println(stderr, "reload rejected: {}", error.what());
                            }
                        }
#ifdef TAUPORT_SERVER
                        current.exports.retire();
#endif
                        activate_tunnels(active, {}, group);
                        group.cancel();
                    }
                );
            }
        );
        return 0;
    }
    catch (const std::exception& error)
    {
        std::println(stderr, "{}", error.what());
        return 1;
    }
}
