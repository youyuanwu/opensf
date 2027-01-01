export module opensf.transport.tls;
import std;
import ssc.tls;
import opensf.transport.credentials;

export namespace opensf::transport::tls
{
    enum class phase { handshaking, open, closing, closed, failed };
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
        session(session &&) noexcept;
        session & operator=(session &&) noexcept;
        ~session();

        [[nodiscard]] phase status() const noexcept;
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
}
