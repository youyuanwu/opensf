#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <ios>
#include <memory>
#include <span>
#include <system_error>

namespace opensf::os
{
    using file_timestamp = std::chrono::sys_time<std::filesystem::file_time_type::duration>;

    // Portable input accepts both separators. Native input retains literal POSIX backslashes.
    enum class path_format { portable, native };
    std::filesystem::path native_path(std::filesystem::path path);
    std::filesystem::path native_path(std::filesystem::path path, path_format format);
    std::expected<std::filesystem::path, std::error_code> qualify_path(std::filesystem::path const & path);
    std::expected<std::filesystem::path, std::error_code> temporary_directory();
    std::error_code create_directory(std::filesystem::path const & path, std::filesystem::perms permissions);
    std::error_code remove_directory(std::filesystem::path const & path, bool recursive, bool clear_read_only);
    std::error_code replace_directory(std::filesystem::path const & source, std::filesystem::path const & destination);
    std::error_code rename_no_replace(std::filesystem::path const & source, std::filesystem::path const & destination);
    std::error_code exchange_paths(std::filesystem::path const & first, std::filesystem::path const & second);
    std::error_code flush_volume(wchar_t drive);

    enum class file_access { read, read_write, write, read_attributes, remove, all };
    enum class file_creation { open_existing, create_new, open_or_create, create_always, truncate_existing };
    enum class file_lock { none, shared, exclusive };
    enum class file_share : unsigned { none = 0, read = 1, write = 2, remove = 4, all = 7, unspecified = 8 };

    // Whether withholding file_share::remove prevents unlinking an open file.
    bool supports_delete_sharing() noexcept;

    struct file_metadata
    {
        std::filesystem::file_type type;
        bool symlink;
        bool read_only;
        std::uint32_t extra_attributes;
        std::uint64_t size;
        file_timestamp created;
        file_timestamp accessed;
        file_timestamp modified;
    };

    std::expected<file_metadata, std::error_code> metadata(std::filesystem::path const & path);

    // Follow links and report storage allocation and status change, not creation time.
    struct file_storage_info
    {
        std::uint64_t size;
        std::uint64_t allocated;
        file_timestamp accessed;
        file_timestamp modified;
        file_timestamp changed;
        bool directory;
    };

    std::expected<file_storage_info, std::error_code> storage_info(std::filesystem::path const & path);
    std::error_code set_file_attributes(std::filesystem::path const & path, bool read_only, std::uint32_t extra_attributes);
    std::error_code unlink_file(std::filesystem::path const & path, bool clear_read_only);
    std::error_code replace_file(std::filesystem::path const & original, std::filesystem::path const & replacement,
        std::filesystem::path const & backup, bool ignore_metadata_errors);
    std::error_code rename_replace(std::filesystem::path const & source, std::filesystem::path const & destination);
    file_timestamp to_system_time(std::filesystem::file_time_type time);
    std::filesystem::file_time_type to_file_time(file_timestamp time);
    bool file_name_matches(std::filesystem::path const & name, std::filesystem::path const & pattern);

    struct file_options
    {
        file_access access = file_access::read;
        file_creation creation = file_creation::open_existing;
        file_lock lock = file_lock::none;
        bool direct_io = false;
        file_share share = file_share::unspecified;
        std::filesystem::perms permissions = std::filesystem::perms::unknown;
        std::uint32_t extra_attributes = 0;
        bool write_through = false;
        bool allow_sparse_creation = true;
    };

    class file
    {
    public:
        file() noexcept;
        file(file &&) noexcept;
        file & operator=(file &&) noexcept;
        ~file();

        static std::expected<file, std::error_code> open(std::filesystem::path const &, file_options = {});
        static std::expected<file, std::error_code> temporary(std::filesystem::path const &);
        static std::error_code copy(std::filesystem::path const & source, std::filesystem::path const & destination, bool overwrite);
        bool is_open() const noexcept;
        std::expected<void, std::error_code> close();
        std::expected<void, std::error_code> try_lock(file_lock);
        std::expected<std::size_t, std::error_code> read(std::span<std::byte>);
        std::expected<std::size_t, std::error_code> write(std::span<std::byte const>);
        std::expected<std::size_t, std::error_code> read_at(std::uint64_t offset, std::span<std::byte>);
        std::expected<std::size_t, std::error_code> write_at(std::uint64_t offset, std::span<std::byte const>);
        std::expected<void, std::error_code> read_exact(std::span<std::byte>);
        std::expected<void, std::error_code> write_all(std::span<std::byte const>);
        std::expected<std::uint64_t, std::error_code> seek(std::int64_t, std::ios_base::seekdir);
        std::expected<std::uint64_t, std::error_code> size() const;
        std::expected<file_timestamp, std::error_code> last_write_time() const;
        std::expected<void, std::error_code> resize(std::int64_t);
        std::expected<void, std::error_code> flush();

        // Interop with adapters that require native open flags or a shared kernel cursor.
        static file adopt(std::intptr_t handle, bool direct_io = false);
        static file borrow(std::intptr_t handle);
        std::intptr_t native_handle() const;
        std::expected<std::intptr_t, std::error_code> duplicate_handle() const;

    private:
        struct state;
        std::unique_ptr<state> state_;
    };
}
