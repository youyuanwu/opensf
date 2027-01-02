// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include "Transport/ClaimsHandlers.h"
#include "Common/DateTime.h"
#include "Common/NativeHandle.h"

namespace Common
{
    class SecurityDescriptor;
    typedef std::shared_ptr<SecurityDescriptor> SecurityDescriptorSPtr;
}

namespace Transport
{
    class ListenInstance;

    struct TlsProvider
    {
        virtual ~TlsProvider() = default;
        virtual Common::ErrorCode Refresh(bool & changed) = 0;
        virtual Common::ErrorCode RefreshIssuers() = 0;
        virtual SecurityContextSPtr CreateContext(IConnectionSPtr const & connection,
            TransportSecuritySPtr const & security, std::wstring const & address, ListenInstance const & instance) = 0;

        Common::DateTime expiration;
        std::wstring thumbprint;
        std::atomic_uint64_t accepted{0};
        std::atomic_uint64_t issuerScans{0};
    };

    class TransportSecurity : public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
        friend class TcpDatagramTransport;
        friend class SecurityContext;
        friend class SecureTransportTests;
        friend class IpcTestBase;
        DENY_COPY(TransportSecurity);

    public:
#if defined(PLATFORM_UNIX)
        using SecurityDescriptorPointer = void *;
#else
        using SecurityDescriptorPointer = PSECURITY_DESCRIPTOR;
#endif

        TransportSecurity(bool isClientOnly = false);
        ~TransportSecurity();

        Common::ErrorCode Set(SecuritySettings const & securitySettings);
        SecuritySettings const & Settings() const;
        std::wstring ToString() const;

        Common::ErrorCode CanUpgradeTo(TransportSecurity const & rhs);

        __declspec (property(get=get_SecurityProvider)) SecurityProvider::Enum SecurityProvider;
        SecurityProvider::Enum get_SecurityProvider() const;

        __declspec (property(get=get_SecurityRequirements)) std::uint32_t SecurityRequirements;
        std::uint32_t get_SecurityRequirements() const;

        __declspec (property(get=get_HeaderSecurity)) ProtectionLevel::Enum MessageHeaderProtectionLevel;
        ProtectionLevel::Enum get_HeaderSecurity() const;

        __declspec (property(get=get_BodySecurity)) ProtectionLevel::Enum MessageBodyProtectionLevel;
        ProtectionLevel::Enum get_BodySecurity() const;

        SecurityCredentialsSPtr Credentails() const;
        void GetCredentials(
            /* [out] */ std::vector<SecurityCredentialsSPtr> & credentials,
            /* [out] */ std::vector<SecurityCredentialsSPtr> & svrCredentials);

        void RefreshX509CredentialsIfNeeded();

        bool UsingWindowsCredential() const;

        std::wstring const & LocalWindowsIdentity();
        bool RunningAsMachineAccount();

        SecurityDescriptorPointer ConnectionAuthSecurityDescriptor() const;
        SecurityDescriptorPointer AdminRoleSecurityDescriptor() const;

        bool SessionExpirationEnabled() const;
        void DisableSecureSessionExpiration() { sessionExpirationEnabled_ = false; }

        std::uint32_t MaxIncomingFrameSize() const;
        std::uint32_t MaxOutgoingFrameSize() const;
        void SetMaxIncomingFrameSize(std::uint32_t value);
        void SetMaxOutgoingFrameSize(std::uint32_t value);

        // Create self-relative security descriptor from owner token and allowed Windows identities.
        // The DACL will contain allowed ACE for the owner SID and each identity in allowedList.
        static Common::ErrorCode CreateSecurityDescriptorFromAllowedList(
            Common::NativeHandle ownerToken,
            bool allowOwner,
            SecuritySettings::IdentitySet const & allowedList,
            std::uint32_t allowedAccess,
            /* [out] */ Common::SecurityDescriptorSPtr & securityDescriptor);

        static Common::ErrorCode GetMachineAccount(/* [out] */ std::wstring & machineAccount);

        static Common::ErrorCode RegisterWindowsFabricSpn();
        static Common::ErrorCode UnregisterWindowsFabricSpn();

        using ClaimsHandler = Transport::ClaimsHandler;
        using ClaimsRetrievalHandler = Transport::ClaimsRetrievalHandler;

        void SetClaimsRetrievalMetadata(ClaimsRetrievalMetadata &&);
        void SetClaimsRetrievalHandler(ClaimsRetrievalHandler const & handler);
        void SetClaimsHandler(ClaimsHandler const & handler);
        void RemoveClaimsRetrievalHandler();
        void RemoveClaimsHandler();

        ClaimsRetrievalMetadataSPtr const & GetClaimsRetrievalMetadata() const;
        ClaimsRetrievalHandler ClaimsRetrievalHandlerFunc() const;
        ClaimsHandler ClaimsHandlerFunc() const;

        bool IsClientOnly() const;
        static bool SupportsSscTls(SecuritySettings const & settings);
        bool UsesSscTls() const { return tlsProvider_ != nullptr; }
        std::uint64_t SscHandshakeCount() const { return tlsProvider_ ? tlsProvider_->accepted.load() : 0; }
        std::uint64_t SscIssuerScanCount() const { return tlsProvider_ ? tlsProvider_->issuerScans.load() : 0; }

        static std::uint32_t GetCredentialRefreshCount();

        static std::uint32_t Test_GetInternalMaxFrameSize(std::uint32_t value) { return GetInternalMaxFrameSize(value); }

    private:
        Common::ErrorCode InitializeLocalWindowsIdentityIfNeeded();

        Common::ErrorCode AcquireCredentials_CallerHoldingWLock();

        static std::wstring AddressToSpn(std::wstring const & address);
        std::wstring GetServerIdentity(std::wstring const & address) const;
        std::wstring GetPeerIdentity(std::wstring const & address) const;

        static std::uint32_t GetInternalMaxFrameSize(std::uint32_t value);

#ifndef PLATFORM_UNIX
        static Common::ErrorCode GetDomainNameDns(_Out_ std::wstring & domain);
        static Common::ErrorCode UpdateWindowsFabricSpn(DS_SPN_WRITE_OP operation);
#endif

        // Copy extra settings not covered by SecuritySettings
        void CopyNonSecuritySettings(TransportSecurity const & other);

        void ReportCertHealthIfNeeded_LockHeld(bool newCredentialLoaded);
        Common::ErrorCode RefreshSscCredentials();

        void Test_SetHeaderProtectionLevel(ProtectionLevel::Enum value);
        void Test_SetBodyProtectionLevel(ProtectionLevel::Enum value);

    private:
        bool initialized_;
        bool isClientOnly_;
        Transport::SecuritySettings securitySettings_;

        std::uint32_t securityRequirements_;
        ProtectionLevel::Enum messageHeaderProtectionLevel_;
        ProtectionLevel::Enum messageBodyProtectionLevel_;
        std::unique_ptr<std::vector<std::byte>> authenticationData_;

        Common::SecurityDescriptorSPtr adminRoleSecurityDescriptor_; // For assigning admin role to clients

        // Windows credential specific settings
        Common::NativeHandle localTokenHandle_;
        std::vector<std::byte> localUserToken_;
        std::wstring localWindowsIdentity_;
        bool runningAsMachineAccount_;
        Common::SecurityDescriptorSPtr connectionAuthSecurityDescriptor_; // For incoming connection authorization

        MUTABLE_RWLOCK(TransportSecurity, credentialLock_);
        std::unique_ptr<TlsProvider> tlsProvider_;
        std::vector<SecurityCredentialsSPtr> credentials_; // SSL/TLS client credentials or Windows dual-purpose credentials
        std::vector<SecurityCredentialsSPtr> svrCredentials_; // SSL/TLS server credentials
        static std::uint32_t credentialRefreshCount_;
        Common::StopwatchTime lastCertHealthReportTime_ = Common::StopwatchTime::Zero;
        Common::LogLevel::Enum lastCertHealthReportLevel_ = Common::LogLevel::Info;

        mutable Common::RwLock claimsHandlerLock_;
        ClaimsRetrievalMetadataSPtr claimsRetrievalMetadata_;
        ClaimsRetrievalHandler claimsRetrievalHandler_;
        ClaimsHandler claimsHandler_;

        bool sessionExpirationEnabled_;

        // Whether to wait for an authorization ack/nack from server side before start sending.
        // will only be set true for client-only transport in secure mode
        bool shouldWaitForAuthStatus_;

        std::uint32_t maxIncomingFrameSize_ = 0;
        std::uint32_t maxOutgoingFrameSize_ = 0;

        static bool AssignAdminRoleToLocalUser;
    };
}
