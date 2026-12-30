// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <stddef.h>
#include "Common/ErrorCode.h"
#include "Common/GlobalFwd.h"
#include "Common/IntegerTypes.h"
#include "Common/SecureString.h"
#include "Common/Thumbprint.h"
#include "Common/Win32Types.h"
#include "Common/X509StoreLocation.h"

namespace Common
{
    class DateTime;

    class AccountHelper
    {
    public:
        // The managed-service-account marker is a protocol value, not a user credential.
        static constexpr auto ServiceAccountPassword = L"_SA_{262E99C9-6160-4871-ACEC-4E61736B6F21}";

        static Common::ErrorCode GetDomainUserAccountName(std::wstring accountName, /* [out] */ std::wstring & username, /* [out] */ std::wstring & domain, /* [out] */ std::wstring & dlnFormatName);
        static Common::ErrorCode GetServiceAccountName(std::wstring accountName, /* [out] */ std::wstring & username, /* [out] */ std::wstring & domain, /* [out] */ std::wstring & dlnFormatName);

        static Common::GlobalWString UPNDelimiter;
        static Common::GlobalWString DLNDelimiter;

        static bool GroupAllowsMemberAddition(std::wstring const & groupName);

        // If canSkipAddCounter is true, the counter is not added if the name size is 20 characters.
        static std::wstring GetAccountName(std::wstring const & name, Win32ULong applicationPackageCounter, bool canSkipAddCounter = false);

        static ErrorCode GetAccountNamesWithCertificateCommonName(
            std::wstring const& commonName,
            X509StoreLocation::Enum storeLocation,
            std::wstring const & storeName,
            bool generateV1Account,
            /* [in][out] */ std::map<std::wstring, std::wstring> & accountNamesMap); // key: account name, value: thumbprint

        static ErrorCode GeneratePasswordForNTLMAuthenticatedUser(
            std::wstring const& accountName,
            Common::SecureString const & passwordSecret,
            /* [in][out] */ Common::SecureString & password);

        static ErrorCode GeneratePasswordForNTLMAuthenticatedUser(
            std::wstring const& accountName,
            Common::SecureString const & passwordSecret,
            X509StoreLocation::Enum storeLocation,
            std::wstring const & x509StoreName,
            std::wstring const & x509Thumbprint,
            /* [in][out] */ Common::SecureString & password);

        static std::wstring GenerateUserAcountNameV1(
            Thumbprint::SPtr const & thumbprint);

        static std::wstring GenerateUserAcountName(
            Thumbprint::SPtr const & thumbprint,
            DateTime const & expirationTime);

        static void ReplaceAccountInvalidChars(/* [in][out] */ std::wstring & accountName);

#if !defined(PLATFORM_UNIX)
        static bool GenerateRandomPassword(/* [out] */ Common::SecureString & password);
#endif

    private:
        static Common::GlobalWString PasswordPrefix;
        static Win32ULong const RandomDigitsInPassword;
        static size_t const MaxCharactersInAccountUsername;
        static int64 const ExpiryBaselineTicks;

        static Common::GlobalWString GroupNameLOCAL;
    };
}
