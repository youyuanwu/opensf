module opensf.transport.credentials;
import :binding;
import std;
import ssc.tls;
import opensf.common.certificates;

namespace opensf::transport::credentials
{
    struct binding
    {
        native_binding value;
    };

    static ssc::result<void> select(
        x509::certificate_collection const & identities, origin from, std::span<std::size_t const> indices,
        ssc::tls::selection_policy const & policy, acquisition & output)
    {
        auto selected = ssc::tls::certificate_selector::select<native_binding>(identities, policy);
        if (!selected) return std::unexpected(selected.error());
        // SSC indexes the compact collection, not the original store matches.
        auto id = [&](std::size_t index)
        {
            return candidate_id{from, indices.empty() ? index : indices[index]};
        };
        auto count = output.usable.size();
        for (auto const & failure : selected->errors)
            output.errors.push_back({id(failure.index), failure.reason});
        for (auto & item : selected->candidates)
        {
            auto start = item.identity.not_before();
            if (!start) return std::unexpected(start.error());
            auto expires = item.identity.not_after();
            if (!expires) return std::unexpected(expires.error());
            auto thumbprint = item.identity.legacy_sha1_thumbprint();
            if (!thumbprint) return std::unexpected(thumbprint.error());
            output.usable.push_back({id(item.index), policy.usage, std::move(item.identity), *start, *expires,
                std::move(*thumbprint), std::make_shared<binding>(std::move(item.credentials))});
        }
        // Stable merge preserves primary precedence at equal expiration.
        if (count != 0)
            std::ranges::inplace_merge(output.usable, output.usable.begin() + count, std::greater{}, &credential::expires);
        return {};
    }

    static ssc::result<void> prepare(
        ssc::provider_context const & provider, source const & input, origin from,
        settings const & config, std::chrono::sys_seconds at, acquisition * client, acquisition * server)
    {
        auto identities = std::get_if<x509::certificate_collection>(&input);
        x509::certificate_collection loaded(provider);
        std::vector<std::size_t> indices;
        if (!identities)
        {
            auto const & query = std::get<store_query>(input);
            auto matches = certs::find_identity_candidates(provider, query.filter, config.store);
            if (!matches) return std::unexpected(matches.error());
            for (std::size_t i = 0; i < matches->size(); ++i)
            {
                auto const & match = (*matches)[i];
                auto start = match.leaf.not_before();
                if (!start) return std::unexpected(start.error());
                auto end = match.leaf.not_after();
                if (!end) return std::unexpected(end.error());
                if (at < *start || at >= *end) continue;

                auto identity = certs::load_identity(provider, match, query.key_path);
                if (!identity)
                {
                    if (client) client->errors.push_back({{from, i}, identity.error()});
                    if (server) server->errors.push_back({{from, i}, identity.error()});
                    continue;
                }
                auto added = loaded.add(*identity);
                if (!added) return std::unexpected(added.error());
                indices.push_back(i);
            }
            identities = &loaded;
        }
        if (identities->selected_provider() != provider.selected_provider())
            return std::unexpected(ssc::error{ssc::errc::provider_mismatch, "credential identities"});

        if (client)
        {
            auto status = select(*identities, from, indices,
                {ssc::tls::role::client, at, config.additional_certificates}, *client);
            if (!status) return status;
        }
        if (server) return select(*identities, from, indices,
            {ssc::tls::role::server, at, config.additional_certificates}, *server);
        return {};
    }

    static ssc::result<void> acquire_roles(ssc::provider_context const & provider,
        settings const & config, std::chrono::sys_seconds at, acquisition * client, acquisition * server)
    {
        auto primary = prepare(provider, config.primary, origin::primary, config, at, client, server);
        if (!primary || !config.secondary) return primary;
        if (!config.use_secondary_if_newer)
        {
            if (client && !client->usable.empty()) client = nullptr;
            if (server && !server->usable.empty()) server = nullptr;
        }
        if (client || server)
            return prepare(provider, *config.secondary, origin::secondary, config, at, client, server);
        return {};
    }

    ssc::result<acquisition> acquire(
        ssc::provider_context const & provider, settings const & config,
        ssc::tls::role usage, std::chrono::sys_seconds at)
    {
        using enum ssc::tls::role;
        if (usage != client && usage != server)
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "credential role"});
        acquisition result;
        auto status = acquire_roles(provider, config, at, usage == client ? &result : nullptr,
            usage == server ? &result : nullptr);
        if (!status) return std::unexpected(status.error());
        return result;
    }

    rotation::rotation(ssc::provider_context provider, required_roles roles, clock now)
        : provider_(std::move(provider)), roles_(roles), now_(std::move(now))
    {
    }

    static bool valid(credential const & value, std::chrono::sys_seconds at)
    {
        return value.valid_from <= at && at < value.expires;
    }

    static bool same_identities(acquisition const & previous, acquisition const & next)
    {
        return std::ranges::equal(previous.usable, next.usable, [](credential const & a, credential const & b)
        {
            return std::ranges::equal(a.identity.raw_data(), b.identity.raw_data());
        });
    }

    ssc::result<refresh_result> rotation::refresh(settings const & config)
    {
        std::lock_guard writer(writer_);
        auto next = std::make_shared<generation>();
        auto client = roles_ == required_roles::client || roles_ == required_roles::both ? &next->client : nullptr;
        auto server = roles_ == required_roles::server || roles_ == required_roles::both ? &next->server : nullptr;
        if (!now_ || (!client && !server))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "credential rotation"});
        auto prepared = acquire_roles(provider_, config, now_(), client, server);
        if (!prepared) return std::unexpected(prepared.error());

        auto at = now_();
        for (auto role : {client, server})
        {
            if (!role) continue;
            if (role->usable.empty() && !role->errors.empty())
                return std::unexpected(role->errors.front().reason);
            std::erase_if(role->usable, [&](credential const & item) { return !valid(item, at); });
            if (role->usable.empty())
                return std::unexpected(ssc::error{x509::store_errc::not_found,
                    role == client ? "no current TLS client credential" : "no current TLS server credential"});
        }
        // Only writers change active_. Compare outside the reader lock, but never
        // infer equal native bindings from equal leaves (key containers and trust can change).
        bool changed = !active_ || !same_identities(active_->client, next->client) ||
            !same_identities(active_->server, next->server);
        std::shared_ptr<generation const> retired;
        {
            std::lock_guard lock(publication_);
            retired = std::exchange(active_, next);
        }
        return refresh_result{changed, std::move(next)};
    }

    ssc::result<std::shared_ptr<credential const>> rotation::preferred(ssc::tls::role usage) const
    {
        using enum ssc::tls::role;
        if (usage != client && usage != server)
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "credential role"});
        std::lock_guard lock(publication_);
        if (active_)
        {
            auto const & entries = usage == client ? active_->client.usable : active_->server.usable;
            if (!entries.empty()) return std::shared_ptr<credential const>(active_, &entries.front());
        }
        return std::unexpected(ssc::error{x509::store_errc::not_found, "no active TLS credential"});
    }

    ssc::result<std::shared_ptr<credential const>> rotation::current(ssc::tls::role usage) const
    {
        auto selected = preferred(usage);
        if (!selected) return std::unexpected(selected.error());
        if (!valid(**selected, now_()))
            return std::unexpected(ssc::error{x509::store_errc::not_found, "TLS credential outside validity period"});
        return selected;
    }

    ssc::result<credential_health> rotation::health(ssc::tls::role usage, std::chrono::seconds safety_margin) const
    {
        if (safety_margin < std::chrono::seconds::zero())
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "credential expiry margin"});
        auto selected = preferred(usage);
        if (!selected) return std::unexpected(selected.error());
        auto const & item = **selected;
        auto at = now_();
        auto status = health_status::healthy;
        if (at < item.valid_from) status = health_status::not_yet_valid;
        else if (at >= item.expires) status = health_status::expired;
        else if (item.expires - at <= safety_margin) status = health_status::expiring;
        return credential_health{status, item.expires, item.thumbprint};
    }

    void rotation::withdraw()
    {
        std::lock_guard writer(writer_);
        std::shared_ptr<generation const> retired;
        {
            std::lock_guard lock(publication_);
            retired.swap(active_);
        }
    }
}
