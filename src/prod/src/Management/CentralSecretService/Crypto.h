// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------
#pragma once

namespace Management
{
     namespace CentralSecretService
    {
        class Crypto
        {
        public:
            Crypto();

            Common::ErrorCode Encrypt(std::wstring const & text, std::wstring & encryptedText) const;
            Common::ErrorCode Decrypt(std::wstring const & encryptedText, Common::SecureString & decryptedText) const;

        private:
            Common::CertContextUPtr certContext_;
        };
    }
}