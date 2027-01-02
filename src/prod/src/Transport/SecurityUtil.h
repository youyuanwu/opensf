// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Transport/SecurityStatus.h"

namespace Common { class Config; class FabricNodeConfig; }

namespace Transport
{
    class SecurityUtil: public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
    public:
        static Common::ErrorCode ReadUseSscTls(
            Common::Config const & config, std::wstring const & section, bool & enabled);
        static bool CanShareSscListener(SecuritySettings const & left, SecuritySettings const & right);

#ifndef PLATFORM_UNIX
        static SecurityStatus VerifyCertificate(
            PCCERT_CONTEXT certContext,
            Common::ThumbprintSet const & certThumbprintsToMatch,
            Common::SecurityConfig::X509NameMap const & x509NamesToMatch,
            bool traceCert,
            std::uint32_t certChainFlags,
            bool shouldIgnoreCrlOffline);
#endif

        static Common::ErrorCode GetX509SvrCredThumbprint(
            Common::X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<Common::X509FindValue> const & findValue,
            /* [in][optional] */ Common::Thumbprint const * loadedCredThumbprint,
            /* [out] */ Common::Thumbprint & thumbprint);

        static Common::ErrorCode GetX509CltCredExpiration(
            Common::X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<Common::X509FindValue> const & findValue,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetX509SvrCredExpiration(
            Common::X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<Common::X509FindValue> const & findValue,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetX509CltCredAttr(
            Common::X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<Common::X509FindValue> const & findValue,
            /* [out] */ Common::Thumbprint & thumbprint,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode GetX509SvrCredAttr(
            Common::X509StoreLocation::Enum certStoreLocation,
            std::wstring const & certStoreName,
            std::shared_ptr<Common::X509FindValue> const & findValue,
            /* [out] */ Common::Thumbprint & thumbprint,
            /* [out] */ Common::DateTime & expiration);

        static Common::ErrorCode AllowDefaultClientsIfNeeded(
            /* [in][out] */ SecuritySettings & serverSecuritySettings,
            Common::FabricNodeConfig const & nodeConfig,
            std::wstring const& traceId);

        static Common::ErrorCode EnableClientRoleIfNeeded(
            /* [in][out] */ SecuritySettings & serverSecuritySettings,
            Common::FabricNodeConfig const & nodeConfig,
            std::wstring const& traceId);
    };
}
