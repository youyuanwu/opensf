// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace Transport
{
    class SecurityContextSsl : public SecurityContext
    {
    public:
        SecurityContextSsl(
            IConnectionSPtr const & connection,
            TransportSecuritySPtr const & transportSecurity,
            std::wstring const & targetName,
            ListenInstance localListenInstance);

        SecurityStatus AuthorizeRemoteEnd() override;

        SecurityStatus DecodeMessage(/* [in][out] */ MessageUPtr & message) override;
        SecurityStatus DecodeMessage(Common::bique<std::byte> & receiveQueue, Common::bique<std::byte> & decrypted) override;

        bool AuthenticateRemoteByClaims() const override;
        bool ShouldPerformClaimsRetrieval() const override;
        void CompleteClaimsRetrieval(Common::ErrorCode const &, std::wstring const & claimsToken) override;
        void CompleteClientAuth(Common::ErrorCode const &, SecuritySettings::RoleClaims const & clientClaims, Common::TimeSpan expiration) override;

        virtual bool AccessCheck(AccessControl::FabricAcl const & acl, std::uint32_t desiredAccess) const override;

#ifndef PLATFORM_UNIX
        SecurityStatus EncodeMessage(/* [in][out] */ MessageUPtr & message) override;
        SecurityStatus EncodeMessage(
            TcpFrameHeader const & frameHeader,
            Message & message,
            Common::ByteBuffer2 & encrypted) override;

        static void TraceCertificate(
            std::wstring const & traceId,
            PCCERT_CONTEXT certContext,
            Common::Thumbprint const & issuerCertThumbprint);

        static SecurityStatus VerifyCertificate(
            std::wstring const & traceId,
            PCCERT_CONTEXT certContext,
            std::uint32_t certChainFlags,
            bool shouldIgnoreCrlOffline,
            bool remoteAuthenticatedAsPeer,
            Common::ThumbprintSet const & certThumbprintsToMatch,
            Common::SecurityConfig::X509NameMap const & x509NamesToMatch,
            bool traceCert,
            /* [out][optional] */ std::wstring * commonNameMatched = nullptr);

        static SecurityStatus Test_VerifyCertificate(/* [in] */ PCCERT_CONTEXT certContext, std::wstring const & commonNameToMatch);

#else
        Common::ErrorCode EncryptFrame(
            Common::ByteBuffer2 const & plaintext,
            Common::ByteBuffer2 & encrypted) override;
#endif

        SecurityStatus ProcessClaimsMessage(MessageUPtr & message) override;

    private:
        void OnInitialize() override;

        SecurityStatus OnNegotiateSecurityContext(
            /* [in] */ MessageUPtr const & inputMessage,
            /* [in][out][optional] */ PSecBufferDesc pOutput,
            /* [out] */ MessageUPtr & outputMessage) override;

        SecurityStatus OnNegotiationSucceeded(SecPkgContext_NegotiationInfo const & negotiationInfo) override;

        SecurityStatus CheckClientAuthHeader(/* [in] */ MessageUPtr const & inputMessage);

#ifndef PLATFORM_UNIX
        SecurityStatus SspiDecrypt(_Inout_ std::byte* input, ULONG inputLength, _Inout_ SecBuffer buffers[4]);
        SecurityStatus DecryptMessageHeaders(_Inout_ std::vector<std::byte> & input, _Out_ ByteBique & output);
        SecurityStatus DecryptMessageBody(_Inout_ MessageUPtr & message);

        Common::SfResult GetSslOutputLimit(ULONG inputBytes, _Out_ ULONG & outputLimit);

        SecurityStatus WriteSslRecord(
            ULONG dataLength,
            _Inout_ std::byte * sslRecord,
            _Out_ ULONG & sslRecordSize);

        static SecurityStatus TryMatchCertThumbprint(
            std::wstring const & traceId,
            PCCERT_CONTEXT certContext,
            Common::Thumbprint const & incoming,
            SecurityStatus certChainErrorStatus,
            std::uint32_t certChainFlags,
            bool onlyCrlOfflineEncountered,
            Common::ThumbprintSet const & thumbprintSet);

        static SecurityStatus GetCertChainContext(
            std::wstring const & traceId,
            _In_ PCCERT_CONTEXT certContext,
            _In_ LPSTR usage,
            std::uint32_t certChainFlags,
            _Out_ Common::CertChainContextUPtr & certChainContext,
            _Out_opt_ Common::X509Identity::SPtr* issuerPubKey,
            _Out_opt_ Common::X509Identity::SPtr* issuerCertThumbprint);

        static SecurityStatus VerifySslCertChain(
            std::wstring const & traceId,
            PCCERT_CHAIN_CONTEXT certChainContext,
            DWORD authType,
            std::uint32_t certChainFlags,
            bool shouldIgnoreCrlOffline,
            bool & onlyCrlOfflineEncountered);

        static bool IsClientAuthenticationCertificate(std::wstring const & traceId, _In_ PCCERT_CONTEXT certContext);
        static bool IsServerAuthenticationCertificate(std::wstring const & traceId, _In_ PCCERT_CONTEXT certContext);
        static bool CertCheckEnhancedKeyUsage(
            std::wstring const & traceId,
            _In_ PCCERT_CONTEXT certContext,
            LPCSTR usageIdentifier);

        static SecurityStatus VerifyAsServerAuthCert(
            std::wstring const & traceId,
            PCCERT_CONTEXT certContext,
            PCCERT_CHAIN_CONTEXT certChainContext,
            Common::Thumbprint const & certThumbprint,
            Common::X509Identity::SPtr const & issuerPubKey,
            Common::X509Identity::SPtr const & issuerCertThumbprint,
            Common::SecurityConfig::X509NameMap const & x509NamesToMatch,
            std::uint32_t certChainFlags,
            bool shouldIgnoreCrlOffline,
            bool onlyCrlOfflineEncountered,
            _Out_opt_ std::wstring * nameMatched = nullptr);
#endif
        static MessageUPtr CreateClaimsTokenErrorMessage(Common::ErrorCode const &);

        void TryAuthenticateRemoteAsPeer();

    private:

#ifdef PLATFORM_UNIX
        static void SslInfoCallbackStatic(const SSL* ssl, int where, int ret);
        void SslInfoCallback(int where, int ret);

        static int CertVerifyCallbackStatic(int, X509_STORE_CTX*);
        int CertVerifyCallback(int, X509_STORE_CTX*);

        SecurityStatus Decrypt(void* buffer, std::size_t capacity, /* [out] */ std::size_t & read);
        static constexpr std::size_t DecryptedPendingMax();

        struct SslDeleter
        {
            void operator()(SSL* ssl) const { SSL_free(ssl); }
        };
        using SslUPtr = std::unique_ptr<SSL, SslDeleter>;

        Common::LinuxCryptUtil cryptUtil_;
        BIO* inBio_ = nullptr;
        BIO* outBio_ = nullptr;
        SslUPtr ssl_;
        Common::LinuxCryptUtil::CertChainErrors certChainErrors_;
#else
        ///
        /// Verifies whether the chain's trust status contains only allowed/non-fatal errors.
        ///
        static inline bool IsExpectedCertChainTrustError(
            PCCERT_CHAIN_CONTEXT certChainContext,
            SecurityStatus certChainValidationStatus,
            Common::SfResult expectedChainValidationStatus,
            std::uint32_t nonFatalCertChainErrorMask)
        {
            return (certChainValidationStatus == expectedChainValidationStatus)                                                 // act on specific validation errors
                && nonFatalCertChainErrorMask                                                                                   // must be a trust error
                && ((certChainContext->TrustStatus.dwErrorStatus & nonFatalCertChainErrorMask) == nonFatalCertChainErrorMask);  // must be an expected trust error
        }

        std::vector<SecurityCredentialsSPtr> svrCredentials_;
        SecPkgContext_StreamSizes streamSizes_;

        class TemplateHelper;

        // SSPI SSL decryption dictates a single input buffer. When and only when input span across multiple 
        // buffers, e.g. bique chunk boundary, such buffers are merged into a continuous one before decryption.
        Common::ByteBuffer2 decryptionInputMergeBuffer_;
#endif

        Common::CertContextUPtr remoteCertContext_;
        std::wstring remoteCommonName_;
        bool remoteAuthenticatedAsPeer_ = false;
        bool claimsMessageReceived_ = false;
        SecuritySettings::RoleClaims clientClaims_;

    };
}
