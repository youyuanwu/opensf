#include "KtlNativeFile.h"

import std;
import opensf.os.file;

namespace ktl::file
{
    namespace fs = std::filesystem;
    namespace utf16 = opensf::utf16;

    template<class Char>
    static std::expected<utf16::string, std::errc> filename(const std::basic_string<Char>& name)
    {
        if constexpr (std::is_same_v<Char, wchar_t>)
        {
            if (!utf16::is_valid(name)) { return std::unexpected(std::errc::illegal_byte_sequence); }
            return name;
        }
        else { return utf16::from_utf8(name); }
    }

    std::expected<fs::path, std::errc> native_path(utf16::view input)
    {
        if (input.empty() || input.contains(L'\0')) { return std::unexpected(std::errc::invalid_argument); }
        if constexpr (std::is_same_v<fs::path::value_type, wchar_t>)
        {
            if (!utf16::is_valid(input)) { return std::unexpected(std::errc::illegal_byte_sequence); }
            return opensf::os::native_path(fs::path(input), opensf::os::path_format::native);
        }
        auto path = utf16::to_utf8(input);
        if (!path) { return std::unexpected(path.error()); }
        return opensf::os::native_path(fs::path(std::move(*path)), opensf::os::path_format::native);
    }

    std::error_code list(const fs::path& path, fs::file_type type, std::vector<utf16::string>& names)
    {
        std::error_code error;
        fs::directory_iterator entry(path, error);
        if (error) { return error; }
        names.clear();
        for (; entry != fs::directory_iterator{}; entry.increment(error))
        {
            if (error) { break; }
            auto status = entry->symlink_status(error);
            if (error == std::errc::no_such_file_or_directory) { continue; }
            if (error) { break; }
            if (status.type() != type) { continue; }

            auto name = filename(entry->path().filename().native());
            if (!name) { return std::make_error_code(name.error()); }
            names.push_back(std::move(*name));
        }
        return error;
    }

    std::expected<utf16::string, std::error_code> read_text(const fs::path& path, std::size_t maximumBytes)
    {
        auto input = opensf::os::file::open(path);
        if (!input) { return std::unexpected(input.error()); }
        auto size = input->size();
        if (!size) { return std::unexpected(size.error()); }
        constexpr auto width = sizeof(utf16::code_unit);
        if (*size < width || *size > maximumBytes)
        {
            return std::unexpected(std::make_error_code(std::errc::file_too_large));
        }
        // Read directly into the final buffer for BOM-tagged UTF-16.
        auto bytes = static_cast<std::size_t>(*size);
        utf16::string buffer((bytes + width - 1) / width, L'\0');
        // KTL distinguishes premature EOF (file_invalid) from a device I/O error.
        auto remaining = std::as_writable_bytes(std::span(buffer)).first(bytes);
        while (!remaining.empty())
        {
            auto count = input->read(remaining);
            if (!count) { return std::unexpected(count.error()); }
            if (!*count) { return std::unexpected(std::make_error_code(std::errc::bad_message)); }
            remaining = remaining.subspan(*count);
        }
        if (buffer.front() == L'\ufeff')
        {
            if (bytes % width) { return std::unexpected(std::make_error_code(std::errc::bad_message)); }
            return buffer;
        }
        auto text = utf16::from_utf8({reinterpret_cast<const char*>(buffer.data()), bytes});
        if (!text) { return std::unexpected(std::make_error_code(std::errc::bad_message)); }
        return std::move(*text);
    }
}
