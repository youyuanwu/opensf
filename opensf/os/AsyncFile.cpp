module;

#include <asio/executor_work_guard.hpp>
#include <asio/post.hpp>
#include <asio/random_access_file.hpp>
#include <asio/thread_pool.hpp>

module opensf.os.async_file;
import std;
import opensf.os.error;

namespace opensf::os
{
    struct async_file_service::impl
    {
        explicit impl(unsigned threads) : pool(std::max(threads, 1u)) {}
        ~impl()
        {
            // Flush callbacks hold I/O work guards and may submit follow-up transfers.
            pool.join();
            flushes.join();
        }

        asio::thread_pool pool;
        asio::thread_pool flushes{2};
    };

    struct async_file::state
    {
        state(asio::thread_pool & pool, asio::thread_pool & flushes) : pool(pool), flushes(flushes), file(pool) {}

        asio::thread_pool & pool;
        asio::thread_pool & flushes;
        asio::random_access_file file;
        std::mutex mutex;

        template<class Byte>
        struct transfer : std::enable_shared_from_this<transfer<Byte>>
        {
            static constexpr bool reading = !std::is_const_v<Byte>;
            using buffer = std::conditional_t<reading, asio::mutable_buffer, asio::const_buffer>;

            std::shared_ptr<state> owner;
            std::uint64_t offset;
            completion done;
            std::stop_token stop;
            std::vector<buffer> storage;
            std::span<buffer> remaining;
            std::size_t total = 0;
#if defined(ASIO_HAS_IO_URING)
            // Asio queues same-direction requests per file object on Linux. Borrow
            // the owned descriptor independently for each outstanding transfer.
            asio::random_access_file stream{owner->pool};
            ~transfer()
            {
                if (stream.is_open()) { stream.release(); }
            }
#else
            // An overlapped Windows handle is bound to its completion port once.
            asio::random_access_file & stream = owner->file;
#endif

            transfer(std::shared_ptr<state> owner, std::uint64_t offset, std::span<std::span<Byte> const> buffers,
                completion done, std::stop_token stop)
                : owner(std::move(owner)), offset(offset), done(std::move(done)), stop(stop)
            {
                storage.reserve(buffers.size());
                for (auto bytes : buffers)
                {
                    if (!bytes.empty()) { storage.emplace_back(bytes.data(), bytes.size()); }
                }
                remaining = storage;
            }

            void advance(std::size_t bytes)
            {
                total += bytes;
                offset += bytes;
                while (!remaining.empty() && bytes >= remaining.front().size())
                {
                    bytes -= remaining.front().size();
                    remaining = remaining.subspan(1);
                }
                if (bytes) { remaining.front() += bytes; }
            }

            void issue()
            {
                auto resume = [self = this->shared_from_this()](std::error_code error, std::size_t bytes) {
                    if (!error && !bytes) { error = reading ? asio::error::eof : std::make_error_code(std::errc::io_error); }
                    self->run(error, bytes);
                };
                std::lock_guard lock(owner->mutex);
#if defined(ASIO_HAS_IO_URING)
                if (!stream.is_open()) { stream.assign(owner->file.native_handle()); }
#endif
                if constexpr (reading) { stream.async_read_some_at(offset, remaining, std::move(resume)); }
                else { stream.async_write_some_at(offset, remaining, std::move(resume)); }
            }

            void run(std::error_code error = {}, std::size_t bytes = 0)
            {
                if (bytes) { advance(bytes); }
                if (error == std::errc::interrupted) { error.clear(); }
                if (!error && !remaining.empty())
                {
                    if (stop.stop_requested()) { error = std::make_error_code(std::errc::operation_canceled); }
                    else if (!std::in_range<std::int64_t>(offset)) { error = std::make_error_code(std::errc::invalid_argument); }
                    else
                    {
                        try { issue(); return; }
                        catch (std::bad_alloc const &) { error = std::make_error_code(std::errc::not_enough_memory); }
                        catch (std::system_error const & e) { error = e.code(); }
                    }
                }
                if (reading && error == asio::error::eof) { error.clear(); }
                done(error ? normalize_system_error(error) : error, total);
            }
        };
    };

    async_file_service::async_file_service(unsigned threads) : impl_(std::make_unique<impl>(threads)) {}
    async_file_service::~async_file_service() = default;

    std::expected<async_file, std::error_code> async_file_service::open(
        std::filesystem::path const & path, file_access access)
    try
    {
        asio::file_base::flags flags;
        switch (access)
        {
        case file_access::read: flags = asio::file_base::read_only; break;
        case file_access::write: flags = asio::file_base::write_only; break;
        case file_access::read_write: flags = asio::file_base::read_write; break;
        default: return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        auto state = std::make_shared<async_file::state>(impl_->pool, impl_->flushes);
        auto name = native_path(path).u8string();
        state->file.open(reinterpret_cast<char const *>(name.c_str()), flags);
        return async_file(std::move(state));
    }
    catch (std::system_error const & error) { return std::unexpected(normalize_system_error(error.code())); }

    std::expected<async_file, std::error_code> async_file_service::adopt(std::intptr_t handle)
    try
    {
        auto state = std::make_shared<async_file::state>(impl_->pool, impl_->flushes);
#if defined(ASIO_HAS_IO_URING)
        if (handle < 0 || !std::in_range<int>(handle)) { return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor)); }
        state->file.assign(static_cast<int>(handle));
#else
        state->file.assign(reinterpret_cast<asio::random_access_file::native_handle_type>(handle));
#endif
        return async_file(std::move(state));
    }
    catch (std::system_error const & error) { return std::unexpected(normalize_system_error(error.code())); }

    void async_file::async_read_at(std::uint64_t offset, std::span<std::span<std::byte> const> buffers,
        completion done, std::stop_token stop)
    {
        auto op = std::make_shared<state::transfer<std::byte>>(state_, offset, buffers, std::move(done), stop);
        asio::post(state_->pool, [op = std::move(op)] { op->run(); });
    }

    void async_file::async_write_at(std::uint64_t offset, std::span<std::span<std::byte const> const> buffers,
        completion done, std::stop_token stop)
    {
        auto op = std::make_shared<state::transfer<std::byte const>>(state_, offset, buffers, std::move(done), stop);
        asio::post(state_->pool, [op = std::move(op)] { op->run(); });
    }

    void async_file::async_flush(completion done, std::stop_token stop)
    {
        // A full barrier is blocking. Retain the file but never hold its submission
        // lock across the barrier, or a slow flush can stall the I/O executor.
        std::intptr_t handle;
        {
            std::lock_guard lock(state_->mutex);
#if defined(ASIO_HAS_IO_URING)
            handle = state_->file.native_handle();
#else
            handle = reinterpret_cast<std::intptr_t>(state_->file.native_handle());
#endif
        }
        asio::post(state_->flushes, [owner = state_, work = asio::make_work_guard(state_->pool),
                                    target = file::borrow(handle), done = std::move(done), stop]() mutable {
            std::error_code error;
            if (stop.stop_requested()) { error = std::make_error_code(std::errc::operation_canceled); }
            else
            {
                auto result = target.flush();
                if (!result) { error = result.error(); }
            }
            done(error ? normalize_system_error(error) : error, 0);
        });
    }
}
