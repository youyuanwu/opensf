module opensf.common.certificates;
import std;
import ssc.x509;
import opensf.os.file;

namespace opensf::common::certificates
{
    namespace fs = std::filesystem;
    using detail::file_error;
    ssc::error_source const detail::file_error_source = ssc::error_source::posix;

    static ssc::result<x509::certificate> read_candidate(
        ssc::provider_context const & provider, fs::path const & path, std::size_t & remaining)
    {
        auto file = os::file::open(path);
        if (!file) return file_error("open certificate", file.error());
        auto size = file->size();
        if (!size) return file_error("measure certificate", size.error());
        if (*size > remaining || *size > x509::certificate_limits{}.max_input_bytes)
            return std::unexpected(ssc::error{ssc::errc::limit_exceeded, "certificate input"});
        remaining -= *size;

        // A Fabric PEM file can also contain chain certificates and private key material.
        ssc::secure_buffer buffer(*size);
        auto read = file->read_exact(buffer.bytes());
        if (!read) return file_error("read certificate", read.error());
        std::byte extra;
        auto trailing = file->read(std::span(&extra, 1));
        if (!trailing) return file_error("read certificate", trailing.error());
        if (*trailing) return std::unexpected(ssc::error{ssc::errc::io_error, "certificate grew during read"});

        ssc::byte_view input = buffer.bytes();
        if (!input.empty() && input.front() != std::byte{0x30})
        {
            std::string_view text(reinterpret_cast<char const *>(input.data()), input.size());
            if (text.starts_with("\xef\xbb\xbf")) text.remove_prefix(3);
            auto first = text.find("-----BEGIN CERTIFICATE-----");
            if (first == text.npos || (first && text[first - 1] != '\n'))
                return std::unexpected(ssc::error{x509::certificate_errc::invalid_encoding, "certificate PEM"});
            text.remove_prefix(first);
            auto footer = text.find("-----END CERTIFICATE-----");
            auto newline = text.find('\n', footer);
            if (newline != text.npos) text = text.substr(0, newline + 1);
            input = std::as_bytes(std::span(text));
        }
        return x509::certificate_loader::load(provider, input);
    }

    static ssc::result<x509::certificate_collection> scan_directory(
        ssc::provider_context const & provider, fs::path const & folder, std::string_view extension)
    {
        if (!extension.starts_with('.') || extension.size() == 1 || extension.contains('/') || extension.contains('\0'))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "certificate extension"});

        x509::directory_store_limits budget;
        std::vector<fs::path> paths;
        std::error_code ec;
        for (fs::recursive_directory_iterator it(folder, ec); !ec && it != std::default_sentinel; it.increment(ec))
        {
            auto const & path = it->path();
            if (!path.native().ends_with(extension) && !path.native().ends_with(".pem")) continue;
            auto regular = it->is_regular_file(ec);
            if (ec) return file_error("inspect certificate entry", ec);
            if (!regular) continue;
            if (paths.size() == budget.max_files)
                return std::unexpected(ssc::error{ssc::errc::limit_exceeded, "certificate file count"});
            paths.push_back(path);
        }
        if (ec) return file_error("enumerate certificate directory", ec);

        // Preserve Fabric's configured-extension pass before the supplemental PEM pass.
        std::ranges::sort(paths, [&](fs::path const & left, fs::path const & right)
        {
            bool a = left.native().ends_with(extension);
            bool b = right.native().ends_with(extension);
            return a != b ? a : left < right;
        });
        x509::certificate_collection result(provider);
        for (auto const & path : paths)
        {
            auto cert = read_candidate(provider, path, budget.max_input_bytes);
            if (!cert) return std::unexpected(cert.error());
            if (cert->raw_data().size() > budget.max_der_bytes || result.size() == budget.max_certificates)
                return std::unexpected(ssc::error{ssc::errc::limit_exceeded, "certificate directory"});
            budget.max_der_bytes -= cert->raw_data().size();
            auto added = result.add(*cert);
            if (!added) return std::unexpected(added.error());
        }
        return result;
    }

    ssc::result<x509::certificate_collection> detail::discover_directory(
        ssc::provider_context const & provider, fs::path const & path)
    {
        return scan_directory(provider, path, ".crt");
    }

    ssc::result<x509::certificate_collection> discover_store(
        ssc::provider_context const & provider, std::string_view name, store_options const & options)
    {
        if (!name.empty() && !detail::store_name_is(name, "my"))
            return std::unexpected(ssc::error{ssc::errc::not_supported, "certificate store name"});
        if (options.location != x509::store_location::local_machine || options.x509_folder.empty() ||
            options.x509_folder.native().contains('\0'))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "Linux certificate store"});
        return scan_directory(provider, options.x509_folder, options.certificate_extension);
    }
}
