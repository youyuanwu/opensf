export module opensf.transport.credentials;
import std;
import ssc.tls;
import opensf.common.certificates;
import opensf.transport.binding;

namespace opensf::transport::credentials
{
    namespace certs = opensf::common::certificates;
    namespace x509 = ssc::x509;

    export struct store_query
    {
        certs::selector filter;
        std::optional<std::filesystem::path> key_path;
    };

    export using source = std::variant<store_query, x509::certificate_collection>;

    export struct settings
    {
        source primary;
        std::optional<source> secondary;
        bool use_secondary_if_newer = false;
        certs::store_options store;
        x509::certificate_collection additional_certificates;
    };

    export enum class origin { primary, secondary };

    export struct candidate_id
    {
        origin from;
        std::size_t index;
    };

    export struct credential
    {
        candidate_id candidate;
        ssc::tls::role usage;
        x509::certificate identity;
        std::chrono::sys_seconds valid_from;
        std::chrono::sys_seconds expires;
        ssc::bytes thumbprint;
        std::shared_ptr<binding const> prepared;
    };

    export struct acquisition_error
    {
        candidate_id candidate;
        ssc::error reason;
    };

    export struct acquisition
    {
        std::vector<credential> usable;
        std::vector<acquisition_error> errors;
    };

    export [[nodiscard]] ssc::result<acquisition> acquire(
        ssc::provider_context const & provider, settings const & config,
        ssc::tls::role usage, std::chrono::sys_seconds at);

    export enum class required_roles { client, server, both };

    export struct generation
    {
        acquisition client;
        acquisition server;
    };

    export struct refresh_result
    {
        bool identities_changed;
        std::shared_ptr<generation const> active;
    };

    export enum class health_status { healthy, expiring, expired, not_yet_valid };

    export struct credential_health
    {
        health_status status;
        std::chrono::sys_seconds expires;
        ssc::bytes thumbprint;
    };

    export class rotation
    {
    public:
        using clock = std::function<std::chrono::sys_seconds()>;

        rotation(ssc::provider_context provider, required_roles roles, clock now = []
        {
            return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
        });

        [[nodiscard]] ssc::result<refresh_result> refresh(settings const & config);
        [[nodiscard]] ssc::result<std::shared_ptr<credential const>> current(ssc::tls::role usage) const;
        [[nodiscard]] ssc::result<credential_health> health(
            ssc::tls::role usage, std::chrono::seconds safety_margin) const;
        void withdraw();

    private:
        [[nodiscard]] ssc::result<std::shared_ptr<credential const>> preferred(ssc::tls::role usage) const;

        ssc::provider_context provider_;
        required_roles roles_;
        clock now_;
        std::mutex writer_;
        mutable std::mutex publication_;
        std::shared_ptr<generation const> active_;
    };
}
