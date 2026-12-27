#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace tau::port
{
/// A version is scoped to an exact canonical path inside a site epoch.
struct object_revision
{
    std::string path;
    std::uint64_t version = 0;
    friend bool operator==(const object_revision&, const object_revision&) = default;
};

/// Opt-in identity and policy for a single native service grant.
struct site_grant
{
    std::string peer;
    std::string account;
    std::string site;
    unsigned lease_seconds = 15;

    // Local edge policy. The publisher cannot change these.
    unsigned priority = 100;
    std::string region;
    unsigned bandwidth_mbps = 1000;
    unsigned max_inflight = 64;

    // Full origin snapshot. Only the publisher sets these.
    std::uint64_t revision = 1;
    std::uint64_t site_version = 1;
    unsigned load_percent = 0;
    bool withdrawn = false;
    std::optional<std::vector<object_revision>> objects;

    friend bool operator==(const site_grant&, const site_grant&) = default;
};

struct tunnel_config
{
    std::string tag;
    std::string role;
    std::string endpoint;
    std::string local;
    std::string token_file;
    std::string certificate_path;
    std::string key_path;
    std::string server_name;
    std::string ca_file;
    std::optional<std::uint32_t> pool_size;
    /// Local transport at both ends. The authenticated work connection always uses TLS over TCP.
    std::string network = "tcp";
    /// The native tunnel and frp v1 are distinct protocols, selected before opening a socket.
    std::string protocol = "tauedge";
    std::optional<std::uint16_t> remote_port;
    /// One exact HTTP Host or TLS SNI registration for frp web proxies.
    std::string domain;
    /// Optional frp v1 yamux transport inside TLS. Existing configurations use independent TLS connections.
    std::optional<bool> tcp_mux;
    std::string secret_file, bind, fallback;
    std::vector<std::string> stun, allow;
    bool xtcp_native_tls = false;
    bool xtcp_random_ports = false;

    std::optional<site_grant> directory{};
    /// Consumed only by the standalone server. No file I/O is enabled by embedded configurations.
    std::optional<std::string> export_file, export_key_file;

    friend bool operator==(const tunnel_config&, const tunnel_config&) = default;
};

} // namespace tau::port
