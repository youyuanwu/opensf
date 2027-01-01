export module opensf.os.async_file;
import std;
export import opensf.os.file;

export namespace opensf::os
{
    class async_file
    {
    public:
        using completion = std::function<void(std::error_code, std::size_t)>;
        using mutable_buffers = std::span<std::span<std::byte> const>;
        using const_buffers = std::span<std::span<std::byte const> const>;

        // Descriptors are copied. Keep the payload alive until the callback.
        // Operations run independently; submit a flush after the relevant writes complete.
        void async_read_at(std::uint64_t offset, mutable_buffers buffers, completion, std::stop_token = {});
        void async_write_at(std::uint64_t offset, const_buffers buffers, completion, std::stop_token = {});
        void async_write_at(std::uint64_t offset, mutable_buffers buffers, completion, std::stop_token = {});
        void async_write_at(std::uint64_t offset, std::initializer_list<std::span<std::byte const>> buffers,
            completion done, std::stop_token stop = {})
        {
            async_write_at(offset, const_buffers(buffers), std::move(done), stop);
        }
        std::expected<void, std::error_code> flush() const;
        void async_flush(completion, std::stop_token = {});

    private:
        friend class async_file_service;
        struct state;
        explicit async_file(std::shared_ptr<state> state) : state_(std::move(state)) {}
        std::shared_ptr<state> state_;
    };

    class async_file_service
    {
    public:
        // The service must outlive its files. Destruction drains accepted operations.
        explicit async_file_service(unsigned threads = 2);
        ~async_file_service();
        std::expected<async_file, std::error_code> open(std::filesystem::path const &, file_access);
        // Bind the open file, not its path. The caller retains ownership of the source.
        std::expected<async_file, std::error_code> bind(file const & source);
        // Transfers ownership on success. Windows requires an unbound OVERLAPPED handle.
        std::expected<async_file, std::error_code> adopt(std::intptr_t handle);

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };
}
