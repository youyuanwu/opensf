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
}
