#include "File.h"
#include <cstdio>
#include <llfio/llfio.hpp>
#include "FileNative.h"

import std;

namespace opensf::os
{
    std::filesystem::path native_path(std::filesystem::path path)
    {
        return native_path(std::move(path), path_format::portable);
    }

    namespace
    {
        namespace io = LLFIO_V2_NAMESPACE;
        using handle = io::file_handle;
        using disposition = io::native_handle_type::disposition;

        template<class T>
        using result = std::expected<T, std::error_code>;

        auto failure(std::errc error) { return std::unexpected(std::make_error_code(error)); }

        auto attributes(bool direct_io)
        {
            auto flags = disposition::file | disposition::kernel_handle | disposition::seekable |
                         disposition::readable | disposition::writable;
            if (direct_io) { flags |= disposition::aligned_io; }
            return flags;
        }

        template<class Operation>
        auto retry(Operation operation)
        {
            auto value = operation();
            while (!value && make_error_code(value.error()) == std::errc::interrupted)
            {
                value = operation();
            }
            return value;
        }
    }

    struct file::state
    {
        explicit state(handle && h) : stream(std::move(h)) {}

        explicit state(std::intptr_t value)
            : stream(native_file::attach(value, attributes(false)), handle::flag::none)
            , borrowed(true)
            , exposed(true)
        {
        }

        ~state()
        {
            if (auto closed = close(); !closed)
            {
                std::fprintf(stderr, "File close failed: %s:%d\n",
                    closed.error().category().name(), closed.error().value());
            }
        }

        result<void> close()
        {
            if (!stream.is_valid()) { return {}; }
            if (borrowed)
            {
                stream.release();
                return {};
            }
            std::error_code unlink_error;
            if (temporary_path)
            {
                // LLFIO's unlink_on_first_close follows a rename. A named temporary
                // belongs to us only while it is still at the original location.
                auto current = stream.current_path();
                if (current && current.value() == *temporary_path)
                {
                    auto removed = stream.unlink();
                    if (!removed) { unlink_error = native_file::translate(make_error_code(removed.error())); }
                }
            }
            auto closed = stream.close();
            if (!closed)
            {
                // Don't let the LLFIO destructor retry close on a potentially reused descriptor.
                stream.release();
                return std::unexpected(native_file::translate(make_error_code(closed.error())));
            }
            if (unlink_error) { return std::unexpected(unlink_error); }
            return {};
        }

        handle stream;
        std::unique_ptr<std::filesystem::path> temporary_path;
        std::mutex mutex;
        std::uint64_t cursor = 0;
        bool borrowed = false;
        bool exposed = false;

        // LLFIO uses positional I/O. Only synchronize the kernel cursor when
        // a caller also accesses the file through a native handle.
        std::error_code sync(bool set)
        {
            if (!exposed) { return {}; }
            return native_file::position(stream.native_handle(), cursor, set);
        }

        template<class Byte>
        result<std::size_t> transfer_at(std::uint64_t offset, std::span<Byte> buffer)
        {
            // LLFIO's Windows requests use 32-bit lengths. Keep the chunk aligned for direct I/O.
            constexpr std::size_t max_transfer = std::numeric_limits<std::uint32_t>::max() & ~4095u;
            auto length = std::min(buffer.size(), max_transfer);
            if (stream.requires_aligned_io() &&
                ((offset | reinterpret_cast<std::uintptr_t>(buffer.data()) | length) & 511u))
            {
                return failure(std::errc::invalid_argument);
            }
            auto count = retry([&] {
                if constexpr (std::is_const_v<Byte>) { return stream.write(offset, {{buffer.data(), length}}); }
                else { return stream.read(offset, {{buffer.data(), length}}); }
            });
            if (!count)
            {
                auto error = native_file::translate(make_error_code(count.error()));
                if (!std::is_const_v<Byte> && native_file::is_eof(error)) { return 0; }
                return std::unexpected(error);
            }
            return count.value();
        }

        template<class Byte>
        result<std::size_t> transfer(std::span<Byte> buffer)
        {
            std::lock_guard guard(mutex);
            if (auto error = sync(false)) { return std::unexpected(error); }
            auto count = transfer_at(cursor, buffer);
            if (!count) { return count; }
            cursor += *count;
            if (auto error = sync(true)) { return std::unexpected(error); }
            return count;
        }
    };

    file::file() noexcept = default;
    file::file(file &&) noexcept = default;
    file & file::operator=(file &&) noexcept = default;
    file::~file() = default;

    result<file> file::open(std::filesystem::path const & path, file_options options)
    {
        using creation = handle::creation;
        creation create;
        bool truncate = false;
        switch (options.creation)
        {
        case file_creation::open_existing: create = creation::open_existing; break;
        case file_creation::create_new: create = creation::only_if_not_exist; break;
        case file_creation::open_or_create: create = creation::if_needed; break;
        case file_creation::create_always: create = creation::if_needed; truncate = true; break;
        case file_creation::truncate_existing: create = creation::open_existing; truncate = true; break;
        default: return failure(std::errc::invalid_argument);
        }
        if (truncate && options.access == file_access::read && options.share == file_share::unspecified)
        {
            return failure(std::errc::invalid_argument);
        }
        auto special = native_file::open_special(path, options, truncate);
        if (!special) { return std::unexpected(special.error()); }
        file out = std::move(*special);
        if (!out.is_open())
        {
            handle::mode mode;
            switch (options.access)
            {
            case file_access::read: mode = handle::mode::read; break;
            case file_access::read_write: mode = handle::mode::write; break;
            default: return failure(std::errc::invalid_argument);
            }
            auto caching = options.direct_io ? handle::caching::only_metadata : handle::caching::all;
            if (options.write_through) { caching = options.direct_io ? handle::caching::none : handle::caching::reads; }
            auto flags = options.allow_sparse_creation ? handle::flag::none : handle::flag::win_disable_sparse_file_creation;
            auto opened = retry([&] { return handle::file({}, path, mode, create, caching, flags); });
            if (!opened) { return std::unexpected(native_file::translate(make_error_code(opened.error()))); }
            out.state_ = std::make_unique<state>(std::move(opened).value());
        }
        io::stat_t info(nullptr);
        auto status = info.fill(out.state_->stream, io::stat_t::want::type);
        if (!status) { return std::unexpected(native_file::translate(make_error_code(status.error()))); }
        if (info.st_type == std::filesystem::file_type::directory) { return failure(std::errc::is_a_directory); }
        if (auto lock = out.try_lock(options.lock); !lock) { return std::unexpected(lock.error()); }
        // Truncating at open would destroy the original contents on a sharing violation.
        if (truncate)
        {
            if (options.access == file_access::read)
            {
                auto error = native_file::truncate_read_only(out.state_->stream.native_handle());
                if (error) { return std::unexpected(error); }
            }
            else if (auto resized = out.resize(0); !resized) { return std::unexpected(resized.error()); }
        }
        return out;
    }

    result<file> file::temporary(std::filesystem::path const & path)
    {
        auto opened = retry([&] {
            return handle::file({}, path, handle::mode::write, handle::creation::only_if_not_exist,
                handle::caching::temporary);
        });
        if (!opened) { return std::unexpected(native_file::translate(make_error_code(opened.error()))); }
        file out;
        out.state_ = std::make_unique<state>(std::move(opened).value());
        auto current = out.state_->stream.current_path();
        if (!current) { return std::unexpected(native_file::translate(make_error_code(current.error()))); }
        out.state_->temporary_path = std::make_unique<std::filesystem::path>(std::move(current).value());
        return out;
    }

    std::error_code file::copy(std::filesystem::path const & source, std::filesystem::path const & destination, bool overwrite)
    {
        auto input = open(source);
        if (!input) { return input.error(); }
        using want = io::stat_t::want;
        io::stat_t from(nullptr), to(nullptr);
        auto status = from.fill(input->state_->stream, want::dev | want::ino | want::type | want::perms);
        if (!status) { return native_file::translate(make_error_code(status.error())); }
        if (from.st_type != std::filesystem::file_type::regular) { return std::make_error_code(std::errc::permission_denied); }

        // Acquire the destination lock and compare the open files before truncating.
        auto output = open(destination, {.access = file_access::write,
            .creation = overwrite ? file_creation::open_or_create : file_creation::create_new,
            .share = file_share::none, .permissions = std::filesystem::perms::none});
        if (!output) { return output.error(); }
        status = to.fill(output->state_->stream, want::dev | want::ino);
        if (!status) { return native_file::translate(make_error_code(status.error())); }
        if (from.st_dev == to.st_dev && from.st_ino == to.st_ino) { return std::make_error_code(std::errc::file_exists); }
        if (auto resized = output->resize(0); !resized) { return resized.error(); }

        std::array<std::byte, 16 * 1024> buffer;
        for (;;)
        {
            auto read = input->read(buffer);
            if (!read) { return read.error(); }
            if (!*read) { break; }
            auto written = output->write_all(std::span(buffer).first(*read));
            if (!written) { return written.error(); }
        }
        // File monitors must see the final permissions at close.
        auto error = native_file::copy_metadata(from, input->state_->stream, output->state_->stream);
        if (error) { return error; }
        auto closed = output->close();
        return closed ? std::error_code{} : closed.error();
    }

    file file::adopt(std::intptr_t value, bool direct_io)
    {
        file out;
        if (value == -1) { return out; }
        handle h(native_file::attach(value, attributes(direct_io)), handle::flag::none);
        out.state_ = std::make_unique<state>(std::move(h));
        native_file::position(out.state_->stream.native_handle(), out.state_->cursor, false);
        return out;
    }

    file file::borrow(std::intptr_t value)
    {
        file out;
        if (value != -1) { out.state_ = std::make_unique<state>(value); }
        return out;
    }

    std::intptr_t file::native_handle() const
    {
        if (!state_) { return -1; }
        std::lock_guard guard(state_->mutex);
        if (!state_->exposed)
        {
            state_->exposed = true;
            native_file::position(state_->stream.native_handle(), state_->cursor, true);
        }
        return native_file::value(state_->stream.native_handle());
    }

    bool file::is_open() const noexcept { return state_ != nullptr; }

    result<std::intptr_t> file::duplicate_handle() const
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        return native_file::duplicate(native_handle());
    }

    result<void> file::close()
    {
        auto closing = std::move(state_);
        return closing ? closing->close() : result<void>{};
    }

    result<void> file::try_lock(file_lock lock)
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        if (lock == file_lock::none) { return {}; }
        if (lock != file_lock::shared && lock != file_lock::exclusive) { return failure(std::errc::invalid_argument); }
        for (;;)
        {
            if (lock == file_lock::shared ? state_->stream.try_lock_file_shared() : state_->stream.try_lock_file())
            {
                return {};
            }
            auto error = native_file::lock_error();
            if (error != std::errc::interrupted) { return std::unexpected(error); }
        }
    }

    result<std::size_t> file::read(std::span<std::byte> buffer)
    {
        if (buffer.empty()) { return 0; }
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        return state_->transfer(buffer);
    }

    result<std::size_t> file::write(std::span<std::byte const> buffer)
    {
        if (buffer.empty()) { return 0; }
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        return state_->transfer(buffer);
    }

    result<std::size_t> file::read_at(std::uint64_t offset, std::span<std::byte> buffer)
    {
        if (buffer.empty()) { return 0; }
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        if (offset > std::numeric_limits<std::int64_t>::max()) { return failure(std::errc::invalid_argument); }
        return state_->transfer_at(offset, buffer);
    }

    result<std::size_t> file::write_at(std::uint64_t offset, std::span<std::byte const> buffer)
    {
        if (buffer.empty()) { return 0; }
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        if (offset > std::numeric_limits<std::int64_t>::max()) { return failure(std::errc::invalid_argument); }
        return state_->transfer_at(offset, buffer);
    }

    result<void> file::read_exact(std::span<std::byte> buffer)
    {
        while (!buffer.empty())
        {
            auto count = read(buffer);
            if (!count) { return std::unexpected(count.error()); }
            if (!*count) { return failure(std::errc::io_error); }
            buffer = buffer.subspan(*count);
        }
        return {};
    }

    result<void> file::write_all(std::span<std::byte const> buffer)
    {
        while (!buffer.empty())
        {
            auto count = write(buffer);
            if (!count) { return std::unexpected(count.error()); }
            if (!*count) { return failure(std::errc::io_error); }
            buffer = buffer.subspan(*count);
        }
        return {};
    }

    result<std::uint64_t> file::size() const
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        auto length = state_->stream.maximum_extent();
        if (!length) { return std::unexpected(native_file::translate(make_error_code(length.error()))); }
        return length.value();
    }

    result<file_timestamp> file::last_write_time() const
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        return native_file::modified(state_->stream);
    }

    result<void> file::resize(std::int64_t length)
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        if (length < 0) { return failure(std::errc::invalid_argument); }
        auto resized = retry([&] { return state_->stream.truncate(length); });
        if (!resized) { return std::unexpected(native_file::translate(make_error_code(resized.error()))); }
        return {};
    }

    result<std::uint64_t> file::seek(std::int64_t offset, std::ios_base::seekdir origin)
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        std::lock_guard guard(state_->mutex);
        std::uint64_t base = 0;
        if (origin == std::ios_base::cur)
        {
            if (auto error = state_->sync(false)) { return std::unexpected(error); }
            base = state_->cursor;
        }
        else if (origin == std::ios_base::end)
        {
            auto length = size();
            if (!length) { return std::unexpected(length.error()); }
            base = *length;
        }
        else if (origin != std::ios_base::beg) { return failure(std::errc::invalid_argument); }

        auto next = base + static_cast<std::uint64_t>(offset);
        if (next > std::numeric_limits<std::int64_t>::max()) { return failure(std::errc::invalid_argument); }
        if (state_->exposed)
        {
            auto error = native_file::position(state_->stream.native_handle(), next, true);
            if (error) { return std::unexpected(error); }
        }
        return state_->cursor = next;
    }

    result<void> file::flush()
    {
        if (!state_) { return failure(std::errc::bad_file_descriptor); }
        auto flushed = retry([&] { return state_->stream.barrier(handle::barrier_kind::wait_all); });
        if (!flushed) { return std::unexpected(native_file::translate(make_error_code(flushed.error()))); }
        return {};
    }
}
