#include "site_export.hpp"

#include <pace/net/buffer.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <limits>
#include <print>
#include <set>
#include <stdexcept>

#include <glaze/json.hpp>

namespace port_cli
{
namespace
{
using namespace tau::port;
using namespace std::chrono;
namespace fs = std::filesystem;
using key_view = std::span<const std::byte>;

std::string hex(key_view bytes)
{
    constexpr std::string_view digits = "0123456789abcdef";
    std::string text;
    text.reserve(bytes.size() * 2);
    for (auto byte : bytes)
    {
        auto value = std::to_integer<unsigned>(byte);
        text.push_back(digits[value >> 4]);
        text.push_back(digits[value & 15]);
    }
    return text;
}

std::string nonce()
{
    std::array<std::byte, 16> bytes{};
    pace::crypto::random_bytes(bytes);
    return hex(bytes);
}

std::string signature(key_view key, std::string_view data)
{
    std::string message = "tauport/site-directory/v1\n";
    message.append(data);
    auto mac = pace::crypto::hmac(pace::crypto::hash::sha256, key, pace::as_bytes(message));
    return hex(mac);
}

std::string read_limited(const fs::path& file, std::size_t limit)
{
    if (!fs::is_regular_file(file) || fs::file_size(file) > limit)
    {
        throw std::invalid_argument("invalid directory export file type or size");
    }
    std::ifstream stream(file, std::ios::binary);
    std::string data(limit + 1, '\0');
    stream.read(data.data(), static_cast<std::streamsize>(data.size()));
    if (!stream.eof() || stream.bad())
    {
        throw std::invalid_argument("cannot read directory export file");
    }
    data.resize(static_cast<std::size_t>(stream.gcount()));
    return data;
}

std::string secret(const fs::path& file)
{
    auto value = read_limited(file, 8192);
    while (!value.empty() && (value.back() == '\r' || value.back() == '\n'))
    {
        value.pop_back();
    }
    return value;
}

std::string existing(const fs::path& path)
{
    auto status = fs::symlink_status(path);
    if (!fs::exists(status))
    {
        return {};
    }
    if (!fs::is_regular_file(status) || fs::hard_link_count(path) != 1)
    {
        throw std::invalid_argument("directory export requires a private regular file");
    }
    auto bytes = read_limited(path, 65536);
    if (bytes.size() <= 65 || bytes[64] != '\n')
    {
        throw std::invalid_argument("refusing to overwrite an unrelated file");
    }
    return bytes;
}

// A process restart can take over only its own authenticated snapshot.
std::int64_t check_owner(const std::string& bytes, key_view key, const site_snapshot& owner)
{
    const auto body = std::string_view(bytes).substr(65);
    site_snapshot decoded;
    if (!pace::crypto::constant_time_equal(pace::as_bytes(signature(key, body)), pace::as_bytes(bytes).first(64))
        || glz::read<glz::opts{.error_on_missing_keys = true}>(decoded, body) || decoded.tag != owner.tag
        || decoded.node != owner.node || decoded.issued_ms <= 0)
    {
        throw std::invalid_argument("existing directory export has the wrong signature or owner");
    }
    return decoded.issued_ms;
}

// The directory is local and writable only by the operator. Check ownership again before
// each replacement, and use atomic no-overwrite creation for the first publication.
void replace(const fs::path& path, const std::string& expected, const std::string& bytes)
{
    const auto temporary = path.parent_path() / (".tauport-" + nonce() + ".tmp");
    std::ofstream stream(temporary, std::ios::binary | std::ios::noreplace);
    if (!stream)
    {
        throw std::runtime_error("cannot create temporary directory export");
    }
    try
    {
        stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        stream.close();
        if (!stream)
        {
            throw std::runtime_error("cannot write directory export");
        }
        const auto prior = existing(path);
        if (prior.empty())
        {
            fs::create_hard_link(temporary, path);
            fs::remove(temporary);
        }
        else if (prior == expected)
        {
            fs::rename(temporary, path);
        }
        else
        {
            throw std::runtime_error("directory export modified by another writer");
        }
    }
    catch (...)
    {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
}
} // namespace

void site_exports::prepare(configuration& settings, const site_exports* previous)
{
    std::set<fs::path> outputs;
    std::vector<std::string> tokens;
    for (auto& item : *settings.tunnel)
    {
        if (!item.export_file && !item.export_key_file)
        {
            continue;
        }
        const auto local = parse_listen(item.local);
        if (item.role != "server" || item.protocol != "tauedge" || item.network != "tcp" || !item.directory || !local
            || !local->port || local->transport == transport::udp
            || (local->host != "127.0.0.1" && local->host != "::1"))
        {
            throw std::invalid_argument("directory export requires a native TCP server grant and fixed loopback local");
        }
        if (!item.export_file || !item.export_key_file || item.export_file->empty() || item.export_key_file->empty()
            || item.export_file->contains('\0') || item.export_key_file->contains('\0'))
        {
            throw std::invalid_argument("expected export_file and export_key_file together");
        }
        const fs::path file = *item.export_file;
        const auto path = fs::canonical(file.parent_path()) / file.filename();
        auto unique = path.string();
#if defined(_WIN32) || defined(__APPLE__)
        std::ranges::transform(unique, unique.begin(), [](unsigned char c) { return std::tolower(c); });
#endif
        if (!outputs.emplace(unique).second)
        {
            throw std::invalid_argument("each directory export requires an exclusive output path");
        }
        auto value = secret(*item.export_key_file);
        if (value.size() < 32 || value.size() > 128 || value.find_first_of("\r\n\0", 0, 3) != std::string::npos)
        {
            throw std::invalid_argument("expected a one-line directory export key of 32 to 128 bytes");
        }
        if (tokens.empty())
        {
            for (const auto& other : *settings.tunnel)
            {
                tokens.push_back(secret(other.token_file));
            }
        }
        if (std::ranges::any_of(
                tokens,
                [&](const std::string& token)
                { return pace::crypto::constant_time_equal(pace::as_bytes(value), pace::as_bytes(token)); }
            ))
        {
            throw std::invalid_argument("directory export key must be independent of tunnel tokens");
        }

        auto& out = entries_[item.tag];
        out.file = path;
        out.snapshot.node = settings.node.id;
        out.snapshot.tag = item.tag;
        out.snapshot.target = detail::format_target({local->host, local->port});
        out.key = pace::crypto::secret_buffer(value.size());
        std::ranges::copy(pace::as_bytes(value), out.key.begin());
        const output* old = nullptr;
        if (previous)
        {
            auto it = previous->entries_.find(item.tag);
            if (it != previous->entries_.end())
            {
                old = &it->second;
                if (pace::crypto::constant_time_equal(old->key, out.key))
                {
                    out.registration = old->registration;
                    out.snapshot.epoch = old->snapshot.epoch;
                }
            }
        }
        out.expected = existing(path);
        if (old)
        {
            out.snapshot.issued_ms = old->snapshot.issued_ms;
        }
        if (!out.expected.empty() && !(old && old->file == path && old->expected == out.expected))
        {
            out.snapshot.issued_ms = std::max(out.snapshot.issued_ms, check_owner(out.expected, out.key, out.snapshot));
        }
        item.export_file.reset();
        item.export_key_file.reset();
    }
}

void site_exports::output::publish()
{
    try
    {
        // Consumers reject frames at or below their last timestamp. A reload or a shutdown can
        // publish twice in the same millisecond, even when the wall clock is well behaved.
        const auto now = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        if (now <= 0 || snapshot.issued_ms == std::numeric_limits<std::int64_t>::max())
        {
            throw std::runtime_error("invalid directory timestamp");
        }
        snapshot.issued_ms = std::max<std::int64_t>(now, snapshot.issued_ms + 1);
        auto body = glz::write_json(snapshot);
        if (!body || body->size() + 65 > 65536)
        {
            throw std::runtime_error("invalid directory snapshot");
        }
        auto bytes = signature(key, *body) + "\n" + *body;
        replace(file, expected, bytes);
        expected = std::move(bytes);
        heartbeat = steady_clock::now() + 800ms;
        failed = false;
    }
    catch (const std::exception& error)
    {
        if (!failed)
        {
            std::println(stderr, "directory export {} failed: {}", snapshot.tag, error.what());
        }
        failed = true;
    }
}

void site_exports::refresh(const tunnel_table& active)
{
    for (auto& [tag, out] : entries_)
    {
        const auto& service = *active.at(tag).instance;
        auto owner = service.registration();
        auto status = service.origin().value();
        auto& data = out.snapshot;
        const bool changed = out.registration.lock() != owner;
        const bool available = status.live && service.available();
        if (!changed && data.available == available && data.origin == status && !out.failed
            && steady_clock::now() < out.heartbeat)
        {
            continue;
        }
        if (changed)
        {
            data.epoch = nonce();
            out.registration = owner;
        }
        data.available = available;
        data.origin = std::move(status);
        data.objects = service.object_versions();
        out.publish();
    }
}

void site_exports::retire(const site_exports* replacement)
{
    for (auto& [tag, out] : entries_)
    {
        if (replacement)
        {
            const auto next = replacement->entries_.find(tag);
            if (next != replacement->entries_.end() && next->second.file == out.file)
            {
                continue;
            }
        }
        out.snapshot.available = false;
        out.snapshot.origin.live = false;
        out.publish();
    }
}
} // namespace port_cli
