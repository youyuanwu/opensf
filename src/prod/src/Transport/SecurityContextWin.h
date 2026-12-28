// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Transport
{
    // For Kerberos and Negotiate
    class SecurityContextWin : public SecurityContext
    {
    public:
        SecurityContextWin(
            IConnectionSPtr const & connection,
            TransportSecuritySPtr const & transportSecurity,
            std::wstring const & targetName,
            ListenInstance localListenInstance);

        ~SecurityContextWin();

        static bool Supports(SecurityProvider::Enum provider);

        SecurityStatus EncodeMessage(_Inout_ MessageUPtr & message) override;
        SecurityStatus EncodeMessage(
            TcpFrameHeader const & frameHeader,
            Message & message,
            Common::ByteBuffer2 & encrypted) override;

        SecurityStatus DecodeMessage(_Inout_ MessageUPtr & message) override;
        SecurityStatus DecodeMessage(Common::bique<byte> & receiveQueue, Common::bique<byte> & decrypted) override;

        SecurityStatus ProcessClaimsMessage(MessageUPtr & message) override;

        SecurityStatus AuthorizeRemoteEnd() override;

        void CompleteClaimsRetrieval(Common::ErrorCode const &, std::wstring const &) override { };
        void CompleteClientAuth(Common::ErrorCode const &, SecuritySettings::RoleClaims const & clientClaims, Common::TimeSpan expiration) override;

        virtual bool AccessCheck(AccessControl::FabricAcl const & acl, DWORD desiredAccess) const override;

    private:
        void OnInitialize() override;

        SecurityStatus OnNegotiateSecurityContext(
            _In_ MessageUPtr const & inputMessage,
            _Inout_opt_ PSecBufferDesc pOutput,
            _Out_ MessageUPtr & outputMessage) override;

        SecurityStatus OnNegotiationSucceeded(SecPkgContext_NegotiationInfo const & negotiationInfo) override;

        bool AccessCheck(
            _In_ PSECURITY_DESCRIPTOR securityDescriptor,
            DWORD desiredAccess,
            _In_ PGENERIC_MAPPING genericMapping) const;

        SecurityStatus EncryptMessagePart(
            _Inout_ std::vector<byte> & token,
            _Inout_ std::vector<byte> & data,
            _Inout_ std::vector<byte> & padding);

        SecurityStatus DecryptMessageHeaders(
            _Inout_ std::vector<byte> & token,
            _Inout_ std::vector<byte> & data,
            _Inout_ std::vector<byte> & padding);

        SecurityStatus DecryptMessageBody(
            _Inout_ MessageUPtr & message,
            _Inout_ std::vector<byte> & token,
            _Inout_ std::vector<byte> & padding);

        SecurityStatus CalculateSignature(MessageUPtr const & message, bool headers, std::vector<byte> & signature);
        SecurityStatus VerifySignature(MessageUPtr const & message, bool headers, std::vector<byte> & signature);

        SecurityStatus EncryptMessage(TcpFrameHeader const & frameHeader, Message & message, Common::ByteBuffer2 & encrypted);
        SecurityStatus DecryptMessage(Common::bique<byte> & receiveQueue, Common::bique<byte> & decrypted);

        SecurityStatus SignMessage(TcpFrameHeader const & frameHeader, Message & message, Common::ByteBuffer2 & signedMessage);
        SecurityStatus VerifySignedMessage(Common::bique<byte> & receiveQueue, Common::bique<byte> & output);

        void SignatureBuffers(
            SecurityBuffers & buffers,
            MessageUPtr const & message,
            bool headers,
            std::vector<byte> & signature);

        SecurityStatus AuthorizeWindowsClient();

        void TraceRemoteSid() const;
        void TryTraceRemoteGroupSidAndLocalSecuritySettings() const;

    private:
        SecPkgContext_Sizes sizes_;
        HANDLE remoteToken_ = INVALID_HANDLE_VALUE;
        uint maxEncryptSize_ = Common::SecurityConfig::GetConfig().WindowsSecurityMaxEncryptSize;
    };
}
