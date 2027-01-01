module opensf.common.certificates;
import std;
import ssc.x509;

namespace opensf::common::certificates
{
    ssc::error_source const detail::file_error_source = ssc::error_source::win32;

    ssc::result<x509::certificate_collection> detail::discover_directory(
        ssc::provider_context const & provider, std::filesystem::path const & path)
    {
        auto store = x509::certificate_store::open_directory(provider, path, x509::open_mode::read_only);
        if (!store) return std::unexpected(store.error());
        return store->certificates();
    }

    ssc::result<x509::certificate_collection> discover_store(
        ssc::provider_context const & provider, std::string_view name, store_options const & options)
    {
        x509::store_name store;
        if (name.empty() || detail::store_name_is(name, "my")) store = x509::store_name::my;
        else if (detail::store_name_is(name, "root")) store = x509::store_name::root;
        else if (detail::store_name_is(name, "ca")) store = x509::store_name::certificate_authority;
        else return std::unexpected(ssc::error{ssc::errc::not_supported, "certificate store name"});
        auto opened = x509::certificate_store::open(provider, store, options.location, x509::open_mode::read_only);
        if (!opened) return std::unexpected(opened.error());
        return opened->certificates();
    }

    ssc::result<std::vector<identity_candidate>> find_identity_candidates(
        ssc::provider_context const & provider, selector const & filter, store_options const & options)
    {
        auto snapshot = discover_store(provider, "My", options);
        if (!snapshot) return std::unexpected(snapshot.error());
        auto selected = find_all(provider, *snapshot, filter);
        if (!selected) return std::unexpected(selected.error());
        std::vector<identity_candidate> matches;
        matches.reserve(selected->size());
        for (auto const & leaf : *selected) matches.push_back({leaf, std::nullopt});
        return matches;
    }

    ssc::result<x509::certificate> load_identity(
        ssc::provider_context const & provider, identity_candidate const & candidate,
        std::optional<std::filesystem::path> const & key_path)
    {
        if (candidate.leaf.selected_provider() != provider.selected_provider())
            return std::unexpected(ssc::error{ssc::errc::provider_mismatch, "certificate identity"});
        if (candidate.certificate_path || key_path)
            return std::unexpected(ssc::error{ssc::errc::not_supported, "Windows file identity"});
        // Check acquisition without stripping the store context needed by Schannel.
        auto key = candidate.leaf.get_private_key();
        if (!key) return std::unexpected(key.error());
        return candidate.leaf;
    }
}
