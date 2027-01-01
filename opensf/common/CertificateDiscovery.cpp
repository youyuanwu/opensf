module opensf.common.certificates;
import std;
import ssc.x509;

namespace opensf::common::certificates
{
    namespace fs = std::filesystem;

    bool detail::store_name_is(std::string_view name, std::string_view lower)
    {
        return std::ranges::equal(name, lower, {}, [](char ch)
        {
            return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch;
        });
    }

    std::unexpected<ssc::error> detail::file_error(std::string_view operation, std::error_code ec)
    {
        std::error_code code = ssc::errc::io_error;
        if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory)
            code = x509::store_errc::store_not_found;
        else if (ec == std::errc::permission_denied || ec == std::errc::operation_not_permitted)
            code = x509::store_errc::access_denied;
        return std::unexpected(ssc::error{code, operation, file_error_source, static_cast<std::uint64_t>(ec.value())});
    }

    ssc::result<x509::certificate_collection> discover_path(
        ssc::provider_context const & provider, fs::path const & path)
    {
        if (path.empty() || path.native().contains(fs::path::value_type{}))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "certificate path"});
        std::error_code ec;
        auto status = fs::status(path, ec);
        if (ec) return detail::file_error("inspect certificate path", ec);
        if (fs::is_directory(status)) return detail::discover_directory(provider, path);
        if (!fs::is_regular_file(status))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "certificate file"});
        auto cert = x509::certificate_loader::load_file(provider, path);
        if (!cert) return std::unexpected(cert.error());
        x509::certificate_collection result(provider);
        auto added = result.add(*cert);
        if (!added) return std::unexpected(added.error());
        return result;
    }
}
