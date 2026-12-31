export module opensf.os.ipc_socket;
import std;

export namespace opensf::os::ipc_socket
{
    using result = std::expected<int, std::error_code>;
    using completion = std::function<void(result)>;

    result listen(std::uint64_t address) noexcept;
    void close(int socket) noexcept;

    class service
    {
    public:
        service();
        ~service();

        // Setup errors return without a callback. Successful accept/connect transfers
        // ownership of the connected socket to the callback.
        std::error_code async_accept(int listener, completion done, std::stop_token stop = {});
        std::error_code async_connect(std::uint64_t address, completion done, std::stop_token stop = {});

        // Keep buffers and outgoing descriptors alive through completion. Descriptor receives
        // return the payload byte count (capped at the buffer size), but store only descriptors.
        std::error_code async_send(int socket, std::span<std::byte const> data, bool descriptors,
            completion done, std::stop_token stop = {});
        std::error_code async_receive(int socket, std::span<std::byte> data, bool descriptors,
            completion done, std::stop_token stop = {});

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };
}
