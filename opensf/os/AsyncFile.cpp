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
    static std::error_code file_error(std::error_code error) noexcept
    {
        // Standalone Asio uses its own category for native OS error numbers.
        if (error.category() == asio::system_category()) { return native_error_code(error.value()); }
        return normalize_system_error(error);
    }

    struct async_file_service::impl
    {
        explicit impl(unsigned threads) : pool(std::max(threads, 1u))
        {
            // Initialize the native file service before callers create or truncate a path.
            asio::random_access_file initialize(pool);
        }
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

        os::file borrow()
        {
            std::lock_guard lock(mutex);
#if defined(ASIO_HAS_IO_URING)
            return os::file::borrow(file.native_handle());
#else
            return os::file::borrow(reinterpret_cast<std::intptr_t>(file.native_handle()));
#endif
        }

        template<class Buffer>
        struct transfer
        {
            static constexpr bool reading = std::is_same_v<Buffer, asio::mutable_buffer>;

            std::shared_ptr<state> owner;
            std::uint64_t offset;
            completion done;
            std::stop_token stop;
            std::array<Buffer, 2> local;
            std::unique_ptr<Buffer[]> overflow;
            std::span<Buffer> remaining;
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

            template<class Buffers>
            transfer(std::shared_ptr<state> owner, std::uint64_t offset, Buffers buffers,
                completion done, std::stop_token stop)
                : owner(std::move(owner)), offset(offset), done(std::move(done)), stop(stop)
            {
                if (buffers.size() > local.size()) { overflow = std::make_unique<Buffer[]>(buffers.size()); }
                auto storage = overflow ? overflow.get() : local.data();
                std::size_t count = 0;
                for (auto bytes : buffers)
                {
                    if (!bytes.empty()) { storage[count++] = Buffer(bytes.data(), bytes.size()); }
                }
                remaining = {storage, count};
            }

            static void start(std::shared_ptr<state> const & owner, std::uint64_t offset, auto buffers,
                completion done, std::stop_token stop)
            try
            {
                auto op = std::make_shared<transfer>(owner, offset, buffers, std::move(done), stop);
                asio::post(owner->pool, [op = std::move(op)] { run(op); });
            }
            catch (std::system_error const & error) { throw std::system_error(file_error(error.code())); }

            bool advance(std::size_t bytes)
            {
                total += bytes;
                offset += bytes;
                while (!remaining.empty() && bytes >= remaining.front().size())
                {
                    bytes -= remaining.front().size();
                    remaining = remaining.subspan(1);
                }
                if (bytes) { remaining.front() += bytes; }
                return bytes != 0;
            }

            void issue(auto resume)
            {
                std::lock_guard lock(owner->mutex);
#if defined(ASIO_HAS_IO_URING)
                if (!stream.is_open()) { stream.assign(owner->file.native_handle()); }
#endif
                if constexpr (reading) { stream.async_read_some_at(offset, remaining, std::move(resume)); }
                else { stream.async_write_some_at(offset, remaining, std::move(resume)); }
            }

            static void run(std::shared_ptr<transfer> const & op, std::error_code error = {}, std::size_t bytes = 0)
            {
                if (bytes)
                {
                    bool partialBuffer = op->advance(bytes);
                    if (reading && partialBuffer && !error)
                    {
                        // A short read can end inside a direct-I/O block. Retrying at
                        // that unaligned offset would turn a successful EOF into EINVAL.
                        std::lock_guard lock(op->owner->mutex);
                        auto size = op->stream.size(error);
                        if (!error && op->offset == size) { op->remaining = {}; }
                    }
                }
                if (error == std::errc::interrupted) { error.clear(); }
                if (!error && !op->remaining.empty())
                {
                    if (op->stop.stop_requested()) { error = std::make_error_code(std::errc::operation_canceled); }
                    else if (!std::in_range<std::int64_t>(op->offset)) { error = std::make_error_code(std::errc::invalid_argument); }
                    else
                    {
                        try
                        {
                            op->issue([op](std::error_code ec, std::size_t count) {
                                if (!ec && !count) { ec = reading ? asio::error::eof : std::make_error_code(std::errc::io_error); }
                                run(op, ec, count);
                            });
                            return;
                        }
                        catch (std::bad_alloc const &) { error = std::make_error_code(std::errc::not_enough_memory); }
                        catch (std::system_error const & e) { error = e.code(); }
                    }
                }
                if (reading && error == asio::error::eof) { error.clear(); }
                op->done(error ? file_error(error) : error, op->total);
            }
        };
    };

    async_file_service::async_file_service(unsigned threads)
    try : impl_(std::make_unique<impl>(threads)) {}
    catch (std::system_error const & error) { throw std::system_error(file_error(error.code())); }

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
    catch (std::system_error const & error) { return std::unexpected(file_error(error.code())); }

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
    catch (std::bad_alloc const &) { return std::unexpected(std::make_error_code(std::errc::not_enough_memory)); }
    catch (std::system_error const & error) { return std::unexpected(file_error(error.code())); }

    void async_file::async_read_at(std::uint64_t offset, mutable_buffers buffers,
        completion done, std::stop_token stop)
    {
        state::transfer<asio::mutable_buffer>::start(state_, offset, buffers, std::move(done), stop);
    }

    void async_file::async_write_at(std::uint64_t offset, const_buffers buffers,
        completion done, std::stop_token stop)
    {
        state::transfer<asio::const_buffer>::start(state_, offset, buffers, std::move(done), stop);
    }

    void async_file::async_write_at(std::uint64_t offset, mutable_buffers buffers,
        completion done, std::stop_token stop)
    {
        state::transfer<asio::const_buffer>::start(state_, offset, buffers, std::move(done), stop);
    }

    std::expected<void, std::error_code> async_file::flush() const
    {
        return state_->borrow().flush();
    }

    void async_file::async_flush(completion done, std::stop_token stop)
    try
    {
        // A full barrier is blocking. Retain the file but never hold its submission
        // lock across the barrier, or a slow flush can stall the I/O executor.
        asio::post(state_->flushes, [owner = state_, work = asio::make_work_guard(state_->pool),
                                    target = state_->borrow(), done = std::move(done), stop]() mutable {
            std::error_code error;
            if (stop.stop_requested()) { error = std::make_error_code(std::errc::operation_canceled); }
            else
            {
                auto result = target.flush();
                if (!result) { error = result.error(); }
            }
            done(error ? file_error(error) : error, 0);
        });
    }
    catch (std::system_error const & error) { throw std::system_error(file_error(error.code())); }
}
