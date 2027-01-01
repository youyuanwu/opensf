export module opensf.transport.credentials;
import std;
import ssc.tls;
import opensf.common.certificates;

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

    struct binding;

    export struct credential
    {
        candidate_id candidate;
        ssc::tls::role usage;
        x509::certificate identity;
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
}
