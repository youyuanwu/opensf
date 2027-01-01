module;
#include <openssl/err.h>
#include <openssl/ssl.h>

module opensf.transport.tls:records;
import std;
import ssc.tls.openssl;

namespace opensf::transport::tls
{
    struct engine
    {
        ssc::tls::openssl::verification_context context;

        static std::unexpected<ssc::error> failure(std::string_view operation)
        {
            return std::unexpected(ssc::error{ssc::errc::provider_failure, operation,
                ssc::error_source::openssl, ERR_peek_last_error()});
        }

        ssc::result<void> initialize()
        {
            auto ssl = context.native_handle();
            std::unique_ptr<BIO, decltype(&BIO_free)> in(BIO_new(BIO_s_mem()), BIO_free);
            std::unique_ptr<BIO, decltype(&BIO_free)> out(BIO_new(BIO_s_mem()), BIO_free);
            if (!in || !out) return failure("BIO_new");
            SSL_set_bio(ssl, in.release(), out.release());
            SSL_set_options(ssl, SSL_OP_NO_RENEGOTIATION);
            return {};
        }

        ssc::result<void> feed(ssc::byte_view input)
        {
            ERR_clear_error();
            std::size_t count = 0;
            if (!input.empty() && (BIO_write_ex(SSL_get_rbio(context.native_handle()),
                input.data(), input.size(), &count) != 1 || count != input.size()))
                return failure("BIO_write_ex");
            return {};
        }

        ssc::result<void> drain(ssc::bytes & output)
        {
            auto bio = SSL_get_wbio(context.native_handle());
            auto size = BIO_ctrl_pending(bio);
            if (!size) return {};
            auto start = output.size();
            output.resize(start + size);
            std::size_t count = 0;
            if (BIO_read_ex(bio, output.data() + start, size, &count) != 1 || count != size)
                return failure("BIO_read_ex");
            return {};
        }

        ssc::result<bool> handshake(ssc::byte_view input, ssc::bytes & output,
            std::optional<ssc::tls::peer_validation_result> & peer)
        {
            if (auto fed = feed(input); !fed) return std::unexpected(fed.error());
            auto ssl = context.native_handle();
            auto rc = SSL_do_handshake(ssl);
            auto error = rc == 1 ? SSL_ERROR_NONE : SSL_get_error(ssl, rc);
            auto native = ERR_peek_last_error();
            if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
            if (error == SSL_ERROR_WANT_READ) return false;
            if (rc == 1) return true;
            // OpenSSL can reject a presented certificate inside the handshake.
            auto decision = context.verify_remote_certificate();
            if (decision) peer = std::move(*decision);
            else if (decision.error().code != ssc::errc::invalid_state) return std::unexpected(decision.error());
            return std::unexpected(ssc::error{ssc::errc::provider_failure, "SSL_do_handshake",
                ssc::error_source::openssl, native});
        }

        ssc::result<std::size_t> encrypt(ssc::byte_view plaintext, ssc::bytes & output)
        {
            ERR_clear_error();
            std::size_t count = 0;
            if (SSL_write_ex(context.native_handle(), plaintext.data(), plaintext.size(), &count) != 1)
                return failure("SSL_write_ex");
            if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
            return count;
        }

        ssc::result<bool> decrypt(ssc::byte_view input, ssc::bytes & plaintext, ssc::bytes & output)
        {
            if (auto fed = feed(input); !fed) return std::unexpected(fed.error());
            auto ssl = context.native_handle();
            plaintext.resize(16384);
            std::size_t count = 0;
            auto rc = SSL_read_ex(ssl, plaintext.data(), plaintext.size(), &count);
            auto error = rc == 1 ? SSL_ERROR_NONE : SSL_get_error(ssl, rc);
            if (rc != 1 && error != SSL_ERROR_WANT_READ && error != SSL_ERROR_ZERO_RETURN)
                return failure("SSL_read_ex");
            plaintext.resize(count);
            if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
            return error == SSL_ERROR_ZERO_RETURN;
        }

        ssc::result<void> shutdown(ssc::bytes & output)
        {
            ERR_clear_error();
            if (SSL_shutdown(context.native_handle()) < 0) return failure("SSL_shutdown");
            return drain(output);
        }
    };
}
