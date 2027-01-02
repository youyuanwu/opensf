// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Hosting2
{
    class RepositoryAuthConfig
        : public Common::IFabricJsonSerializable
    {
    public:
        RepositoryAuthConfig();

        ~RepositoryAuthConfig();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(RepositoryAuthConfig::AccountNameParameter, AccountName);
            fields.Field(RepositoryAuthConfig::PasswordParameter, Password);
            fields.Field(RepositoryAuthConfig::EmailParameter, Email, !Email.empty());
        }

    public:
        std::wstring AccountName;
		std::wstring Password;
		std::wstring Email;

        static Common::WStringLiteral const AccountNameParameter;
        static Common::WStringLiteral const PasswordParameter;
        static Common::WStringLiteral const EmailParameter;
    };
}
