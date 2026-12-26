#pragma once

#include <tau/port/model.hpp>
#include <tau/net/listen.hpp>

namespace tau::port
{
using net::target;
using net::parse_listen;
using net::transport;

struct problem
{
    std::string path;
    std::string message;
};

struct configuration
{
    struct identity
    {
        std::string id;
        bool dual_stack = true;
    };
    identity node;
    std::optional<std::vector<tunnel_config>> tunnel;
};

void check_settings(std::vector<problem>& out, const std::vector<tunnel_config>& tunnels);
} // namespace tau::port
