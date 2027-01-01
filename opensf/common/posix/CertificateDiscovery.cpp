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

    struct directory_snapshot
    {
        x509::certificate_collection leaves;
        std::vector<fs::path> paths;
    };

    static ssc::result<directory_snapshot> scan_directory(
        ssc::provider_context const & provider, fs::path const & folder, std::string_view extension)
    {
        if (!extension.starts_with('.') || extension.size() == 1 || extension.contains('/') || extension.contains('\0'))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "certificate extension"});

        x509::directory_store_limits budget;
        directory_snapshot snapshot{x509::certificate_collection(provider), {}};
        auto & paths = snapshot.paths;
        std::error_code ec;
        auto root = fs::absolute(folder, ec);
        if (ec) return file_error("resolve certificate directory", ec);
        for (fs::recursive_directory_iterator it(root, ec); !ec && it != std::default_sentinel; it.increment(ec))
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
        auto & result = snapshot.leaves;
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
        return snapshot;
    }

    ssc::result<x509::certificate_collection> detail::discover_directory(
        ssc::provider_context const & provider, fs::path const & path)
    {
        auto snapshot = scan_directory(provider, path, ".crt");
        if (!snapshot) return std::unexpected(snapshot.error());
        return std::move(snapshot->leaves);
    }

    static ssc::result<directory_snapshot> scan_store(
        ssc::provider_context const & provider, std::string_view name, store_options const & options)
    {
        if (!name.empty() && !detail::store_name_is(name, "my"))
            return std::unexpected(ssc::error{ssc::errc::not_supported, "certificate store name"});
        if (options.location != x509::store_location::local_machine || options.x509_folder.empty() ||
            options.x509_folder.native().contains('\0'))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "Linux certificate store"});
        return scan_directory(provider, options.x509_folder, options.certificate_extension);
    }

    ssc::result<x509::certificate_collection> discover_store(
        ssc::provider_context const & provider, std::string_view name, store_options const & options)
    {
        auto snapshot = scan_store(provider, name, options);
        if (!snapshot) return std::unexpected(snapshot.error());
        return std::move(snapshot->leaves);
    }

    ssc::result<std::vector<identity_candidate>> find_identity_candidates(
        ssc::provider_context const & provider, selector const & filter, store_options const & options)
    {
        auto snapshot = scan_store(provider, "My", options);
        if (!snapshot) return std::unexpected(snapshot.error());

        // Filter by source index, not by DER: two copies can have different keys beside them.
        x509::certificate_collection single(provider);
        std::vector<identity_candidate> matches;
        if (snapshot->leaves.empty())
        {
            auto checked = find_all(provider, single, filter);
            if (!checked) return std::unexpected(checked.error());
        }
        for (std::size_t i = 0; i < snapshot->leaves.size(); ++i)
        {
            auto const & leaf = snapshot->leaves.at(i);
            single.clear();
            auto added = single.add(leaf);
            if (!added) return std::unexpected(added.error());
            auto selected = find_all(provider, single, filter);
            if (!selected) return std::unexpected(selected.error());
            if (!selected->empty()) matches.push_back({leaf, std::move(snapshot->paths[i])});
        }
        if (matches.size() < 2) return matches;
        auto order = detail::order_by_expiry(matches.size(),
            [&](std::size_t i) -> auto const & { return matches[i].leaf; });
        if (!order) return std::unexpected(order.error());
        std::vector<identity_candidate> sorted;
        sorted.reserve(matches.size());
        for (auto const & entry : *order) sorted.push_back(std::move(matches[entry.second]));
        return sorted;
    }

    static ssc::result<void> check_identity_file(fs::path const & path)
    {
        if (path.empty() || path.native().contains('\0'))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "identity path"});
        std::error_code ec;
        auto regular = fs::is_regular_file(path, ec);
        if (ec) return file_error("inspect identity file", ec);
        if (!regular) return std::unexpected(ssc::error{ssc::errc::invalid_argument, "identity file"});
        return {};
    }

    ssc::result<x509::certificate> load_identity(
        ssc::provider_context const & provider, identity_candidate const & candidate,
        std::optional<fs::path> const & key_path)
    {
        if (candidate.leaf.selected_provider() != provider.selected_provider())
            return std::unexpected(ssc::error{ssc::errc::provider_mismatch, "certificate identity"});
        if (!candidate.certificate_path)
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "missing identity path"});
        auto const & path = *candidate.certificate_path;
        if (auto checked = check_identity_file(path); !checked) return std::unexpected(checked.error());
        if (key_path)
        {
            if (auto checked = check_identity_file(*key_path); !checked) return std::unexpected(checked.error());
            std::error_code ec;
            if (fs::equivalent(path, *key_path, ec))
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "separate identity key"});
            if (ec) return file_error("compare identity paths", ec);
        }
        auto identity = x509::certificate_loader::load_pem_file(provider, path, key_path);
        if (!identity && identity.error().code == ssc::errc::io_error)
        {
            // SSC reports missing and inaccessible files alike. Diagnose only failed reads.
            auto file = os::file::open(path);
            if (!file) return file_error("open identity certificate", file.error());
            if (key_path)
            {
                auto key = os::file::open(*key_path);
                if (!key) return file_error("open identity key", key.error());
            }
        }
        if (!identity) return std::unexpected(identity.error());
        if (!std::ranges::equal(candidate.leaf.raw_data(), identity->raw_data()))
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "selected certificate changed"});
        return identity;
    }
}
