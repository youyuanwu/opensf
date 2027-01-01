module;
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define SECURITY_WIN32
#include <windows.h>
#include <security.h>
#include <schannel.h>

module opensf.transport.tls:records;
import std;
import ssc.tls.schannel;

namespace opensf::transport::tls
{
    struct engine
    {
        ssc::tls::schannel::verification_context context;
        std::wstring target;
        bool started = false;
        ssc::bytes partial;
        SecPkgContext_StreamSizes sizes{};

        static std::unexpected<ssc::error> failure(std::string_view operation, SECURITY_STATUS status)
        {
            return std::unexpected(ssc::error{ssc::errc::provider_failure, operation,
                ssc::error_source::sspi, static_cast<DWORD>(status)});
        }

        ssc::result<void> initialize()
        {
            target = context.target_name();
            return {};
        }

        SECURITY_STATUS step(std::span<std::byte> input, ssc::bytes & output, bool shutdown = false)
        {
            SecBuffer incoming[]{{static_cast<ULONG>(input.size()), SECBUFFER_TOKEN, input.data()}, {}};
            SecBufferDesc in{SECBUFFER_VERSION, 2, incoming};
            SecBuffer token{0, SECBUFFER_TOKEN, nullptr};
            SecBufferDesc out{SECBUFFER_VERSION, 1, &token};
            ULONG attributes = 0;
            TimeStamp expiry{};
            auto handle = context.native_handle();
            auto previous = started ? handle : nullptr;
            auto flags = context.request_flags();
            auto status = !target.empty()
                ? InitializeSecurityContextW(context.credential_handle(), previous, target.data(),
                    flags | ISC_REQ_ALLOCATE_MEMORY, 0, SECURITY_NATIVE_DREP, started && !shutdown ? &in : nullptr,
                    0, handle, &out, &attributes, &expiry)
                : AcceptSecurityContext(context.credential_handle(), previous, shutdown ? nullptr : &in,
                    flags | ASC_REQ_ALLOCATE_MEMORY, SECURITY_NATIVE_DREP, handle, &out, &attributes, &expiry);
            std::unique_ptr<void, decltype(&FreeContextBuffer)> owner(token.pvBuffer, FreeContextBuffer);
            if (token.cbBuffer)
            {
                auto data = static_cast<std::byte const *>(token.pvBuffer);
                output.insert(output.end(), data, data + token.cbBuffer);
            }
            if (incoming[1].BufferType == SECBUFFER_EXTRA && incoming[1].cbBuffer) return SEC_E_INVALID_TOKEN;
            if (status == SEC_E_OK || status == SEC_I_CONTINUE_NEEDED) started = true;
            return status;
        }

        ssc::result<bool> handshake(ssc::bytes & input, ssc::bytes & output,
            std::optional<ssc::tls::peer_validation_result> &)
        {
            if (!partial.empty())
            {
                partial.insert(partial.end(), input.begin(), input.end());
                partial.swap(input);
                partial.clear();
            }
            auto status = step(input, output);
            if (status == SEC_E_INCOMPLETE_MESSAGE)
            {
                if (input.size() > 1024 * 1024)
                    return std::unexpected(ssc::error{ssc::errc::limit_exceeded, "Schannel handshake input"});
                partial.swap(input);
                return false;
            }
            if (status == SEC_I_CONTINUE_NEEDED) return false;
            if (status != SEC_E_OK) return failure("Schannel handshake", status);
            status = QueryContextAttributesW(context.native_handle(), SECPKG_ATTR_STREAM_SIZES, &sizes);
            if (status != SEC_E_OK) return failure("Schannel stream sizes", status);
            return true;
        }

        ssc::result<std::size_t> encrypt(ssc::byte_view plaintext, ssc::bytes & output)
        {
            auto size = std::min<ULONG>(sizes.cbMaximumMessage, static_cast<ULONG>(plaintext.size()));
            output.resize(sizes.cbHeader + size + sizes.cbTrailer);
            auto data = output.data() + sizes.cbHeader;
            std::copy_n(plaintext.begin(), size, data);
            SecBuffer parts[]{{sizes.cbHeader, SECBUFFER_STREAM_HEADER, output.data()},
                {size, SECBUFFER_DATA, data}, {sizes.cbTrailer, SECBUFFER_STREAM_TRAILER, data + size}, {}};
            SecBufferDesc message{SECBUFFER_VERSION, 4, parts};
            auto status = EncryptMessage(context.native_handle(), 0, &message, 0);
            if (status != SEC_E_OK)
            {
                output.clear();
                return failure("EncryptMessage", status);
            }
            output.resize(parts[0].cbBuffer + parts[1].cbBuffer + parts[2].cbBuffer);
            return size;
        }

        ssc::result<bool> decrypt(ssc::bytes & input, ssc::bytes & plaintext, ssc::bytes & output)
        {
            SecBuffer parts[4]{{static_cast<ULONG>(input.size()), SECBUFFER_DATA, input.data()}};
            SecBufferDesc message{SECBUFFER_VERSION, 4, parts};
            auto status = DecryptMessage(context.native_handle(), &message, 0, nullptr);
            if (status == SEC_I_CONTEXT_EXPIRED) return true;
            if (status == SEC_I_RENEGOTIATE)
            {
                // Only TLS 1.3 post-handshake control messages may reuse the verified context.
                SecPkgContext_ConnectionInfo info{};
                status = QueryContextAttributesW(context.native_handle(), SECPKG_ATTR_CONNECTION_INFO, &info);
                if (status != SEC_E_OK) return failure("Schannel connection info", status);
                if (info.dwProtocol != SP_PROT_TLS1_3_CLIENT && info.dwProtocol != SP_PROT_TLS1_3_SERVER)
                    return std::unexpected(ssc::error{ssc::errc::not_supported, "TLS renegotiation"});
                std::span<std::byte> extra;
                for (auto const & part : parts)
                    if (part.BufferType == SECBUFFER_EXTRA && part.cbBuffer)
                        extra = {static_cast<std::byte *>(part.pvBuffer), part.cbBuffer};
                status = step(extra, output);
                if (status != SEC_E_OK) return failure("Schannel post-handshake token", status);
                return false;
            }
            if (status != SEC_E_OK) return failure("DecryptMessage", status);
            for (auto const & part : parts)
            {
                if (!part.cbBuffer) continue;
                if (part.BufferType == SECBUFFER_EXTRA) return failure("Schannel extra record", SEC_E_INVALID_TOKEN);
                if (part.BufferType != SECBUFFER_DATA) continue;
                auto data = static_cast<std::byte const *>(part.pvBuffer);
                plaintext.insert(plaintext.end(), data, data + part.cbBuffer);
            }
            return false;
        }

        ssc::result<void> shutdown(ssc::bytes & output)
        {
            DWORD command = SCHANNEL_SHUTDOWN;
            SecBuffer token{sizeof(command), SECBUFFER_TOKEN, &command};
            SecBufferDesc input{SECBUFFER_VERSION, 1, &token};
            auto status = ApplyControlToken(context.native_handle(), &input);
            if (status != SEC_E_OK) return failure("ApplyControlToken", status);
            status = step({}, output, true);
            if (status != SEC_E_OK && status != SEC_I_CONTEXT_EXPIRED)
                return failure("Schannel shutdown", status);
            return {};
        }
    };
}
