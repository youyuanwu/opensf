// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/SecurityFwd.h"

namespace Management
{
    namespace ImageStore
    {
        class ImageStoreFactory
        {
        public:
            static Common::ErrorCode CreateImageStore(
                /* [out] */ ImageStoreUPtr & imageStore,
                Common::SecureString const & storeUri,
                int minTransferBPS,
                Api::IClientFactoryPtr const &,
				bool const isInternal,
                std::wstring const & workingDirectory,
                std::wstring const & localCachePath = L"",
                std::wstring const & localRoot = L"");

            static Common::ErrorCode CreateImageStore(
                /* [out] */ ImageStoreUPtr & imageStore,
                Common::SecureString const & storeUri,
                int minTransferBPS,
                std::wstring const & localCachePath = L"",
                std::wstring const & localRoot = L"");

            static bool TryParseFileImageStoreConnectionString(
                Common::SecureString const & imageStoreConnectionString,
                /* [out] */ std::wstring & rootUri,
                /* [out] */ std::wstring & accountName,
                /* [out] */ Common::SecureString & accountPassword,
                /* [out] */ ServiceModel::SecurityPrincipalAccountType::Enum & accountType);

            static Common::ErrorCode GetAccessToken(
                std::wstring const & accountName,
                Common::SecureString const & accountPassword,
                ServiceModel::SecurityPrincipalAccountType::Enum const & accountType,
                /* [out] */ Common::AccessTokenSPtr & imageStoreAccessToken);

        private:
            static Common::GlobalWString AccountNameKey;
            static Common::GlobalWString AccountPasswordKey;
            static Common::GlobalWString AccountTypeKey;

            static Common::GlobalWString DomainUser_AccountType;
            static Common::GlobalWString ManagedServiceAccount_AccountType;
        };
    }
}
