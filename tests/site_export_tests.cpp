#include <pace/net.hpp>
#include <pace/runtime.hpp>
#include "certs.hpp"
#include "site_export.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <string>

#include <doctest/doctest.h>
#include <glaze/json.hpp>

namespace
{
using namespace tau::port;
using namespace port_cli;
namespace fs = std::filesystem;

struct fixture
{
    fs::path root = fs::temp_directory_path()
                    / std::format("tauport-test-{}", std::chrono::steady_clock::now().time_since_epoch().count());
    std::string token = std::string(40, 't');
    std::string key = std::string(32, 's');
    tunnel_config item;

    fixture()
    {
        REQUIRE(fs::create_directory(root));
        item.tag = "home";
        item.role = "server";
        item.local = "127.0.0.1:8081";
        item.endpoint = "127.0.0.1:8082";
        item.token_file = (root / "token").string();
        item.certificate_path = (root / "cert").string();
        item.key_path = (root / "key").string();
        item.export_file = (root / "site").string();
        item.export_key_file = (root / "signing").string();
        item.directory = site_grant{.peer = "publisher", .account = "owner", .site = "example"};
        std::ofstream(item.token_file) << token << '\n';
        std::ofstream(item.certificate_path) << hysteria2_test::localhost_pem;
        std::ofstream(item.key_path) << hysteria2_test::localhost_key;
        std::ofstream(*item.export_key_file, std::ios::binary) << key << "\r\n";
    }

    ~fixture()
    {
        std::error_code ignored;
        fs::remove_all(root, ignored);
    }

    configuration config() const
    {
        return {{"edge"}, std::vector{item}};
    }

    site_snapshot read() const
    {
        std::ifstream file(*item.export_file, std::ios::binary);
        std::string bytes{std::istreambuf_iterator<char>(file), {}};
        REQUIRE(bytes.size() > 65);
        REQUIRE(bytes[64] == '\n');
        const auto data = bytes.substr(65);
        REQUIRE(data.back() == '}');
        CHECK_FALSE(data.contains('\n'));
        CHECK_FALSE(data.contains(token));
        CHECK_FALSE(data.contains(key));
        auto mac = pace::crypto::hmac(
            pace::crypto::hash::sha256,
            pace::as_bytes(key),
            pace::as_bytes("tauport/site-directory/v1\n" + data)
        );
        std::string signature;
        for (auto octet : mac)
        {
            signature += std::format("{:02x}", std::to_integer<unsigned>(octet));
        }
        REQUIRE(signature == bytes.substr(0, 64));
        site_snapshot value;
        REQUIRE_FALSE(glz::read<glz::opts{.error_on_missing_keys = true}>(value, data));
        return value;
    }
};
} // namespace

TEST_CASE("directory export: only a standalone server can export a fixed loopback native TCP grant")
{
    fixture f;
    std::vector<problem> errors;
    check_settings(errors, {f.item});
    CHECK_FALSE(errors.empty());
    auto invalid = [&](auto change)
    {
        auto config = f.config();
        change(config.tunnel->front());
        CHECK_THROWS(site_exports{}.prepare(config, nullptr));
    };
    invalid([](auto& t) { t.export_key_file.reset(); });
    invalid([](auto& t) { t.export_file.reset(); });
    invalid([](auto& t) { t.directory.reset(); });
    invalid([](auto& t) { t.role = "client"; });
    invalid([](auto& t) { t.protocol = "frp"; });
    invalid([](auto& t) { t.network = "udp"; });
    invalid([](auto& t) { t.local = "0.0.0.0:9000"; });
    invalid([](auto& t) { t.local = "[::1]:0"; });
    invalid([](auto& t) { t.export_key_file = t.token_file; });
    for (auto invalid_key : {std::string(31, 'a'), std::string(129, 'a'), f.token, f.key + "\nextra"})
    {
        std::ofstream(*f.item.export_key_file) << invalid_key;
        invalid([](auto&) {});
    }
}

TEST_CASE("directory export: duplicate and foreign output paths are rejected before activation")
{
    fixture f;
    auto config = f.config();
    auto other = f.item;
    other.tag = "second";
    other.export_file = (f.root / "." / "site").string();
    config.tunnel->push_back(other);
    CHECK_THROWS(site_exports{}.prepare(config, nullptr));
    CHECK_FALSE(fs::exists(*f.item.export_file));
    config = f.config();
    std::ofstream(*f.item.export_file) << "unrelated";
    CHECK_THROWS(site_exports{}.prepare(config, nullptr));
    CHECK(fs::file_size(*f.item.export_file) == 9);
}

TEST_CASE("directory export: offline heartbeat, ownership, reload and credential epochs")
{
    fixture f;
    pace::run(
        [&](pace::io_context& io) -> pace::task<void>
        {
            {
                auto endpoint = pace::tcp::listen(io, {"127.0.0.1", 0});
                auto local = pace::tcp::listen(io, {"127.0.0.1", 0});
                f.item.endpoint = std::format("127.0.0.1:{}", endpoint.local_endpoint().port);
                f.item.local = std::format("127.0.0.1:{}", local.local_endpoint().port);
            }
            auto settings = f.config();
            site_exports outputs;
            outputs.prepare(settings, nullptr);
            CHECK_FALSE(fs::exists(*f.item.export_file));
            auto active = prepare_tunnels(settings, {}).next;
            outputs.refresh(active);
            auto first = f.read();
            CHECK(first.node == "edge");
            CHECK(first.tag == "home");
            CHECK(first.target == f.item.local);
            CHECK(first.epoch.size() == 32);
            CHECK(first.epoch.find_first_not_of("0123456789abcdef") == std::string::npos);
            CHECK_FALSE(first.available);
            CHECK_FALSE(first.origin.live);
            CHECK(first.origin.account == "owner");
            CHECK(first.origin.peer == "publisher");
            CHECK(first.origin.site == "example");
            CHECK(first.objects.empty());
            CHECK(first.issued_ms > 0);

            auto next = f.config();
            site_exports reloaded;
            reloaded.prepare(next, &outputs);
            reloaded.refresh(active);
            auto second = f.read();
            CHECK(second.epoch == first.epoch);
            CHECK(second.issued_ms > first.issued_ms);
            reloaded.retire();
            auto withdrawn = f.read();
            CHECK(withdrawn.issued_ms > second.issued_ms);
            CHECK_FALSE(withdrawn.origin.live);

            auto restart = f.config();
            site_exports restarted;
            restarted.prepare(restart, nullptr);
            restarted.refresh(active);
            auto third = f.read();
            CHECK(third.issued_ms > withdrawn.issued_ms);
            CHECK(third.epoch != first.epoch);

            auto other = f.config();
            other.node.id = "another";
            CHECK_THROWS(site_exports{}.prepare(other, nullptr));
            f.key = std::string(64, 'k');
            std::ofstream(*f.item.export_key_file) << f.key;
            auto rotated = f.config();
            CHECK_THROWS(site_exports{}.prepare(rotated, nullptr));
            site_exports update;
            update.prepare(rotated, &restarted);
            update.refresh(active);
            auto fourth = f.read();
            CHECK(fourth.epoch != third.epoch);
            CHECK(fourth.issued_ms > third.issued_ms);

            std::ofstream(*f.item.export_file) << "do not overwrite";
            update.retire();
            CHECK(fs::file_size(*f.item.export_file) == 16);
            co_return;
        }
    );
}
