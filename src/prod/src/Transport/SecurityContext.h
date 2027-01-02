// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include "Transport/SecurityStatus.h"

namespace Common { class ByteBuffer2; }

namespace Transport
{
    class TcpFrameHeader;

    class SecurityContext : public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>, public std::enable_shared_from_this<SecurityContext>
    {
        DENY_COPY(SecurityContext);

    public:
        SecurityContext(
            IConnectionSPtr const & connection,
            TransportSecuritySPtr const & transportSecurity,
            std::wstring const & targetName,
            ListenInstance localListenInstance);

        virtual ~SecurityContext() = 0;

        static bool UsesTls(SecurityProvider::Enum provider);

        static SecurityContextSPtr Create(
            IConnectionSPtr const & connection,
            TransportSecuritySPtr const & transportSecurity,
            std::wstring const & targetName,
            ListenInstance localListenInstance);

        SecurityStatus NegotiateSecurityContext(MessageUPtr const & input, /* [out] */ MessageUPtr & output);
        bool NegotiationSucceeded() const { return negotiationState_ == SEC_E_OK; }
        bool ShouldCheckVerificationHeaders() const { return NegotiationSucceeded() && shouldCheckVerificationHeaders_; }

        bool FramingProtectionEnabled() const { return framingProtectionEnabled_; }
        void EnableFramingProtection();
        void DisableFramingProtection();

        bool ShouldWaitForConnectionAuthStatus() const;
        Common::ErrorCode FaultToReport() const;
        SecurityStatus ConnectionAuthorizationState() const { return connectionAuthorizationState_; }
        bool ConnectionAuthorizationPending() const;
        bool ConnectionAuthorizationSucceeded() const { return connectionAuthorizationState_ == SEC_E_OK; }
        bool ConnectionAuthorizationFailed() const { return connectionAuthorizationState_ < 0; }

#ifdef PLATFORM_UNIX
        // Protect one complete TCP or lease frame and return all of its owned ciphertext.
        virtual Common::ErrorCode EncryptFrame(
            Common::ByteBuffer2 const & plaintext,
            Common::ByteBuffer2 & encrypted) = 0;
#else
        virtual SecurityStatus EncodeMessage(/* [in][out] */ MessageUPtr & message) = 0;
        virtual SecurityStatus EncodeMessage(
            TcpFrameHeader const & frameHeader,
            Message & message,
            Common::ByteBuffer2 & encrypted) = 0;
#endif

        virtual SecurityStatus DecodeMessage(/* [in][out] */ MessageUPtr & message) = 0;
        virtual SecurityStatus DecodeMessage(Common::bique<std::byte> & receiveQueue, Common::bique<std::byte> & decrypted) = 0;
        virtual Common::ErrorCode TakeTlsControl(bool, std::vector<std::byte> &) { return Common::ErrorCodeValue::InvalidOperation; }
        virtual SecurityStatus ProcessClaimsMessage(MessageUPtr & message) = 0;

        virtual SecurityStatus AuthorizeRemoteEnd() = 0;

        virtual bool AuthenticateRemoteByClaims() const;
        virtual bool ShouldPerformClaimsRetrieval() const;
        virtual void CompleteClaimsRetrieval(Common::ErrorCode const &, std::wstring const & localClaims) = 0;
        virtual void CompleteClientAuth(Common::ErrorCode const & error, SecuritySettings::RoleClaims const & clientClaims, Common::TimeSpan expiration) = 0;

        virtual bool AccessCheck(AccessControl::FabricAcl const & acl, std::uint32_t desiredAccess) const = 0;

        // Input "allowedRoles" is a bitmask, each bit represents a role,
        // return value is true iff one of the roles is enabled for this SecurityContext
        bool IsInRole(RoleMask::Enum allowedRoles, RoleMask::Enum effectiveRole = RoleMask::Enum::None);

        void ScheduleSessionExpiration(Common::TimeSpan expiration);

        TransportSecurity const & TransportSecurity() const;

        MessageUPtr CreateConnectionAuthMessage(Common::ErrorCode const & authStatus);

        void AddSecurityNegotiationHeader(Message & message);
        void AddVerificationHeaders(Message & message);

        void TryGetIncomingSecurityNegotiationHeader(Message & message);
        bool CheckVerificationHeadersIfNeeded(Message & message);

    protected:
        bool NegotiationStarted() const;
        SecurityStatus QueryAttributes(std::uint32_t ulAttribute, /* [out] */ void* pBuffer);
        wchar_t* TargetName() const;

        MessageUPtr CreateSecurityNegoMessage(/* [in] */ PSecBufferDesc pBuffers);
        static void FreeSecurityBuffers(std::vector<Common::const_buffer> const & buffers, void *);
        static void FreeEncryptedBuffer(std::vector<Common::const_buffer> const &, void * state);
        static void FreeByteBuffer(std::vector<Common::const_buffer> const &, void * state);
        static SecurityStatus GetMergedMessageBody(MessageUPtr const & inputMessage, std::vector<std::byte> & merged);

        PCtxtHandle IscInputContext();
        PCtxtHandle AscInputContext();

        static void ReportSecurityApiSlow(wchar_t const* api, Common::TimeSpan duration, Common::TimeSpan threshold);

    private:
        void Initialize();
        virtual void OnInitialize() = 0;
        void SetNegotiationStartIfNeeded();

        virtual SecurityStatus OnNegotiateSecurityContext(
            /* [in] */ MessageUPtr const & inputMessage,
            /* [in][out][optional] */ PSecBufferDesc pOutput,
            /* [out] */ MessageUPtr & outputMessage) = 0;

        virtual SecurityStatus OnNegotiationSucceeded(SecPkgContext_NegotiationInfo const & negotiationInfo) = 0;

        void CreateSessionExpirationTimer();
        void ScheduleSessionExpirationIfNeeded();
        void AddServerAuthHeaderIfNeeded(Message & message);
        void SearchForServerAuthHeaderOnFirstIncomingMessage(MessageUPtr const & incomingNegoMessage);

        bool IsConnectionAuthorizationFailureRetryable() const { return connectionAuthorizationState_ == CRYPT_E_REVOCATION_OFFLINE; }

        bool IsSessionExpirationEnabled() const;

        void OnRemoteFrameSizeLimit();

    protected:
        const IConnectionWPtr connection_;
        std::wstring const id_;
        TransportSecuritySPtr const transportSecurity_;

        const bool inbound_;
        bool shouldSendServerAuthHeader_;
        bool shouldCheckForIncomingServerAuthHeader_;
        bool remotePromisedToSendConnectionAuthStatus_;
        bool shouldCheckVerificationHeaders_ = true;

        bool framingProtectionEnabled_;

        std::wstring const targetName_;
        std::uint32_t securityRequirements_;

        CtxtHandle hSecurityContext_;
        std::vector<SecurityCredentialsSPtr> credentials_;
        SecurityStatus negotiationState_;
        SecurityStatus connectionAuthorizationState_;
        Common::Win32ULong fContextAttrs_; // Passed to SSPI as PULONG.

        RoleMask::Enum roleMask_;

        Common::DateTime contextExpiration_;
        Common::StopwatchTime sessionExpiration_;
        Common::TimerSPtr sessionExpirationTimer_;

        SecurityNegotiationHeader outgoingSecNegoHeader_;
        SecurityNegotiationHeader incomingSecNegoHeader_;
    };

    class ConnectionAuthMessage : public Serialization::FabricSerializable
    {
    public:
        ConnectionAuthMessage();
        ConnectionAuthMessage(std::wstring const & errorMessage, RoleMask::Enum roleGranted = RoleMask::None);

        std::wstring const & ErrorMessage() const;
        std::wstring && TakeMessage();
        RoleMask::Enum RoleGranted() const { return roleGranted_; }
        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(errorMessage_, roleGranted_);

    private:
        std::wstring errorMessage_;
        RoleMask::Enum roleGranted_ = RoleMask::None;
    };
}
