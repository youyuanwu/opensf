module;

#include <asio/config.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/post.hpp>
#include <asio/thread_pool.hpp>

module opensf.os.network;
import std;
import opensf.os.system;

namespace opensf::os
{
    namespace
    {
        using asio::ip::tcp;

        tcp_addresses collect(tcp::resolver::results_type const & answers)
        {
            std::vector<ip_address> result;
            result.reserve(answers.size());
            for (auto const & entry : answers)
            {
                auto address = entry.endpoint().address();
                if (address.is_v4())
                {
                    auto & ip = result.emplace_back(ip_family::ipv4);
                    std::ranges::copy(address.to_v4().to_bytes(), ip.bytes.begin());
                }
                else
                {
                    auto v6 = address.to_v6();
                    result.push_back({ip_family::ipv6, v6.to_bytes(), static_cast<std::uint32_t>(v6.scope_id())});
                }
            }
            return result;
        }

        struct request
        {
            struct cancel
            {
                request & owner;
                void operator()() const noexcept { owner.resolver.reset(); }
            };

            std::string host;
            std::optional<tcp::resolver> resolver;
            std::optional<std::stop_callback<cancel>> on_stop;
        };
    }

    tcp_addresses detail::resolve_tcp(std::string_view host, ip_family family)
    {
        std::string local;
        if (host.empty())
        {
            auto name = hostname();
            if (!name) return std::unexpected(name.error());
            local = std::move(*name);
            host = local;
        }
        asio::io_context context;
        tcp::resolver resolver(context);
        std::error_code ec;
        auto answers = family == ip_family::any
            ? resolver.resolve(host, "", ec)
            : resolver.resolve(family == ip_family::ipv4 ? tcp::v4() : tcp::v6(), host, "", ec);
        if (ec) return std::unexpected(lookup_error(ec, host, family));
        return collect(answers);
    }

    struct tcp_resolver::impl
    {
        // A canceled getaddrinfo may still occupy a worker until the OS returns.
        asio::thread_pool pool{2, asio::config_from_string{"resolver.threads=2"}};
        ~impl() { pool.join(); }
    };

    tcp_resolver::tcp_resolver() : impl_(std::make_unique<impl>()) {}
    tcp_resolver::~tcp_resolver() = default;

    std::error_code tcp_resolver::async_resolve(std::string host, ip_family family,
        std::function<void(tcp_addresses)> done, std::stop_token stop)
    try
    {
        if (!done) return std::make_error_code(std::errc::invalid_argument);
        if (stop.stop_requested()) return std::make_error_code(std::errc::operation_canceled);

        if (detail::needs_native_lookup(host))
        {
            asio::post(impl_->pool, [host = std::move(host), family, stop, done = std::move(done)] {
                if (!stop.stop_requested())
                {
                    auto result = resolve_tcp_addresses(host, family);
                    if (!stop.stop_requested()) return done(std::move(result));
                }
                done(std::unexpected(std::make_error_code(std::errc::operation_canceled)));
            });
            return {};
        }

        if (host.empty())
        {
            auto local = hostname();
            if (!local) return local.error();
            host = std::move(*local);
        }

        auto op = std::make_shared<request>();
        op->host = std::move(host);
        auto & resolver = op->resolver.emplace(impl_->pool);
        auto complete = [op, family, stop, done = std::move(done)](std::error_code ec, tcp::resolver::results_type answers)
        {
            // A native lookup already in progress may return success after cancellation.
            if (stop.stop_requested() || ec == asio::error::operation_aborted)
                return done(std::unexpected(std::make_error_code(std::errc::operation_canceled)));
            if (ec) return done(std::unexpected(detail::lookup_error(ec, op->host, family)));
            done(collect(answers));
        };
        if (family == ip_family::any)
            resolver.async_resolve(op->host, "", std::move(complete));
        else
            resolver.async_resolve(family == ip_family::ipv4 ? tcp::v4() : tcp::v6(), op->host, "", std::move(complete));

        // Register after initiation: destruction cannot race the call to async_resolve.
        op->on_stop.emplace(stop, request::cancel{*op});
        return {};
    }
    catch (std::system_error const & error) { return error.code(); }
    catch (std::bad_alloc const &) { return std::make_error_code(std::errc::not_enough_memory); }
}
