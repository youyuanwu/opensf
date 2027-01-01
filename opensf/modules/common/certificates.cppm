export module opensf.common.certificates;
import std;
import ssc.x509;

namespace opensf::common::certificates
{
    namespace x509 = ssc::x509;

    export struct store_options
    {
        x509::store_location location = x509::store_location::local_machine;
        std::filesystem::path x509_folder;
        std::string certificate_extension = ".crt";
    };

    export [[nodiscard]] ssc::result<x509::certificate_collection> discover_store(
        ssc::provider_context const & provider, std::string_view name, store_options const & options = {});

    export [[nodiscard]] ssc::result<x509::certificate_collection> discover_path(
        ssc::provider_context const & provider, std::filesystem::path const & path);

    namespace detail
    {
        extern ssc::error_source const file_error_source;
        std::unexpected<ssc::error> file_error(std::string_view operation, std::error_code ec);
        bool store_name_is(std::string_view name, std::string_view lower);
        ssc::result<x509::certificate_collection> discover_directory(
            ssc::provider_context const & provider, std::filesystem::path const & path);
    }

    export struct by_legacy_sha1_thumbprint
    {
        std::string hex;
    };

    export using selector = std::variant<by_legacy_sha1_thumbprint, x509::by_fingerprint,
        x509::by_common_name, x509::by_subject, x509::by_dns_san>;

    ssc::result<x509::certificate_collection> match(
        x509::certificate_collection const & source, by_legacy_sha1_thumbprint const & filter)
    {
        // Fabric permits whitespace between hex octets. Chain policy is not part of the selector.
        std::string hex;
        for (char ch : filter.hex)
        {
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
            {
                if (hex.size() % 2 != 0)
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "thumbprint hex"});
                continue;
            }
            hex.push_back(ch);
        }
        return source.find_by_legacy_sha1_thumbprint(hex);
    }

    ssc::result<x509::certificate_collection> match(
        x509::certificate_collection const & source, auto const & filter)
    {
        return source.find(filter);
    }

    export [[nodiscard]] ssc::result<x509::certificate_collection> find_all(
        ssc::provider_context const & provider, x509::certificate_collection const & source, selector const & filter)
    {
        if (source.selected_provider() != provider.selected_provider())
            return std::unexpected(ssc::error{ssc::errc::provider_mismatch, "certificate selection"});

        auto matches = std::visit([&](auto const & value) { return match(source, value); }, filter);
        if (!matches || matches->size() < 2) return matches;

        // Legacy Common walks its expiry multimap backwards, including equal-expiry entries.
        std::vector<std::pair<std::chrono::sys_seconds, std::size_t>> order;
        order.reserve(matches->size());
        for (std::size_t i = 0; i < matches->size(); ++i)
        {
            auto expiry = matches->at(i).not_after();
            if (!expiry) return std::unexpected(expiry.error());
            order.emplace_back(*expiry, i);
        }
        std::ranges::sort(order, std::greater{});

        x509::certificate_collection sorted(provider);
        for (auto const & entry : order)
        {
            auto added = sorted.add(matches->at(entry.second));
            if (!added) return std::unexpected(added.error());
        }
        return sorted;
    }

    export [[nodiscard]] ssc::result<std::optional<x509::certificate>> find_first(
        ssc::provider_context const & provider, x509::certificate_collection const & source, selector const & filter)
    {
        auto matches = find_all(provider, source, filter);
        if (!matches) return std::unexpected(matches.error());
        if (matches->empty()) return std::nullopt;
        return matches->at(0);
    }
}
