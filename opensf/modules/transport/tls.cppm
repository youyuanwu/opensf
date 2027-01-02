export module opensf.transport.tls;
import std;
import ssc.tls;
import opensf.transport.credentials;

export namespace opensf::transport::tls
{
    enum class phase { handshaking, open, closing, closed, failed };
    inline constexpr std::size_t record_header_size = 5;

    [[nodiscard]] constexpr std::optional<std::size_t> record_size(
        std::span<std::byte const, record_header_size> header)
    {
        auto length = std::to_integer<std::size_t>(header[3]) * 256 + std::to_integer<std::size_t>(header[4]);
        if (length > 16384 + 2048) return std::nullopt;
        return record_header_size + length;
    }

    using options = std::variant<ssc::tls::ssl_client_authentication_options,
        ssc::tls::ssl_server_authentication_options>;

    struct received
    {
        std::size_t consumed = 0;
        ssc::bytes plaintext;
    };

    class session
    {
    public:
        [[nodiscard]] static ssc::result<session> create(credentials::rotation const & source, options policy);
        [[nodiscard]] static ssc::result<session> create(credentials::rotation const & source, ssc::tls::role usage,
            std::function<options(ssc::x509::certificate const &)> const & make_options);
        session(session &&) noexcept;
        session & operator=(session &&) noexcept;
        ~session();

        [[nodiscard]] phase status() const noexcept;
        [[nodiscard]] std::optional<std::chrono::sys_seconds> local_expiration() const noexcept;
        [[nodiscard]] ssc::tls::peer_validation_result const * peer() const & noexcept;
        ssc::tls::peer_validation_result const * peer() const && = delete;
        [[nodiscard]] ssc::byte_view pending_output() const & noexcept;
        ssc::byte_view pending_output() const && = delete;
        [[nodiscard]] ssc::result<void> consume_output(std::size_t count);
        [[nodiscard]] ssc::result<received> receive(ssc::byte_view encrypted);
        [[nodiscard]] ssc::result<std::size_t> send(ssc::byte_view plaintext);
        [[nodiscard]] ssc::result<void> shutdown();

    private:
        struct state;
        explicit session(std::unique_ptr<state> value);
        std::unique_ptr<state> state_;
    };

    struct negotiation
    {
        ssc::bytes token;
        bool complete = false;
    };

    struct decoded
    {
        std::size_t consumed = 0;
        ssc::bytes plaintext;
        bool control_pending = false;
        bool closed = false;
    };

    class frame_adapter
    {
    public:
        explicit frame_adapter(session connection);

        [[nodiscard]] ssc::result<negotiation> negotiate(ssc::byte_view token);
        [[nodiscard]] ssc::result<decoded> decrypt(ssc::byte_view input);
        [[nodiscard]] std::optional<ssc::tls::peer_validation_result> peer() const;

        // Call these in send-queue order. A frame can pick up a pending control record first.
        [[nodiscard]] ssc::result<ssc::bytes> encrypt_frame(ssc::byte_view plaintext);
        [[nodiscard]] ssc::result<ssc::bytes> take_control();
        [[nodiscard]] ssc::result<ssc::bytes> shutdown();

    private:
        [[nodiscard]] ssc::result<void> drain(ssc::bytes & output);
        [[nodiscard]] std::unexpected<ssc::error> fail(ssc::error error);

        mutable std::mutex mutex_;
        session connection_;
        bool failed_ = false;
    };
}
