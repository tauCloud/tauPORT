#pragma once

#include <pace/crypto/primitives.hpp>

#include <chrono>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <tau/port/runtime.hpp>

namespace port_cli
{
struct site_snapshot
{
    std::string node, tag, target;
    std::int64_t issued_ms = 0;
    std::string epoch;
    bool available = false;
    tau::port::tunnel::origin_status origin;
    std::vector<tau::port::object_revision> objects;
};

/// Only the standalone server owns the local publication paths. The listener, reload and timer
/// all run on the same context, so a retired generation can never schedule a late write.
class site_exports
{
public:
    [[nodiscard]] bool empty() const noexcept
    {
        return entries_.empty();
    }

    void prepare(tau::port::configuration& settings, const site_exports* previous);
    void refresh(const tau::port::tunnel_table& active);
    void retire(const site_exports* replacement = nullptr);

private:
    struct output
    {
        std::filesystem::path file;
        pace::crypto::secret_buffer key;
        std::weak_ptr<const void> registration;
        site_snapshot snapshot;
        std::string expected;
        std::chrono::steady_clock::time_point heartbeat{};
        bool failed = false;

        void publish();
    };

    std::map<std::string, output, std::less<>> entries_;
};
} // namespace port_cli
