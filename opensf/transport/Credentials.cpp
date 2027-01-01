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

    static ssc::result<void> prepare(
        ssc::provider_context const & provider, source const & input, origin from,
        certs::store_options const & store, ssc::tls::selection_policy const & policy,
        acquisition & output)
    {
        auto identities = std::get_if<x509::certificate_collection>(&input);
        x509::certificate_collection loaded(provider);
        std::vector<std::size_t> indices;
        if (!identities)
        {
            auto const & query = std::get<store_query>(input);
            auto matches = certs::find_identity_candidates(provider, query.filter, store);
            if (!matches) return std::unexpected(matches.error());
            for (std::size_t i = 0; i < matches->size(); ++i)
            {
                auto const & match = (*matches)[i];
                auto start = match.leaf.not_before();
                if (!start) return std::unexpected(start.error());
                auto end = match.leaf.not_after();
                if (!end) return std::unexpected(end.error());
                if (*policy.verification_time < *start || *policy.verification_time >= *end) continue;

                auto identity = certs::load_identity(provider, match, query.key_path);
                if (!identity)
                {
                    output.errors.push_back({{from, i}, identity.error()});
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

        auto selected = ssc::tls::certificate_selector::select<native_binding>(*identities, policy);
        if (!selected) return std::unexpected(selected.error());
        // SSC indexes the compact collection, not the original store matches.
        auto id = [&](std::size_t index)
        {
            return candidate_id{from, identities == &loaded ? indices.at(index) : index};
        };
        for (auto const & failure : selected->errors)
            output.errors.push_back({id(failure.index), failure.reason});
        for (auto & item : selected->candidates)
        {
            auto expires = item.identity.not_after();
            if (!expires) return std::unexpected(expires.error());
            auto thumbprint = item.identity.legacy_sha1_thumbprint();
            if (!thumbprint) return std::unexpected(thumbprint.error());
            output.usable.push_back({id(item.index), policy.usage, std::move(item.identity), *expires,
                std::move(*thumbprint), std::make_shared<binding>(std::move(item.credentials))});
        }
        return {};
    }

    ssc::result<acquisition> acquire(
        ssc::provider_context const & provider, settings const & config,
        ssc::tls::role usage, std::chrono::sys_seconds at)
    {
        ssc::tls::selection_policy policy{usage, at, config.additional_certificates};
        acquisition result;
        auto primary = prepare(provider, config.primary, origin::primary, config.store, policy, result);
        if (!primary) return std::unexpected(primary.error());
        if (!config.secondary || (!result.usable.empty() && !config.use_secondary_if_newer)) return result;

        auto count = result.usable.size();
        auto secondary = prepare(provider, *config.secondary, origin::secondary, config.store, policy, result);
        if (!secondary) return std::unexpected(secondary.error());
        // Each group is SSC-ranked. Stable merge preserves primary precedence at equal expiration.
        std::ranges::inplace_merge(result.usable, result.usable.begin() + count, std::greater{}, &credential::expires);
        return result;
    }
}
