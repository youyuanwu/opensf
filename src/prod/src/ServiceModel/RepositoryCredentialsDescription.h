// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

import opensf.fabrictypes.internal;

namespace ServiceModel
{
    // <RepositoryCredentials> element.
    struct RepositoryCredentialsDescription : 
        public Serialization::FabricSerializable,
        public Common::IFabricJsonSerializable
    {
    public:
        RepositoryCredentialsDescription(); 

        RepositoryCredentialsDescription(RepositoryCredentialsDescription const & other) = default;
        RepositoryCredentialsDescription(RepositoryCredentialsDescription && other) = default;

        RepositoryCredentialsDescription & operator = (RepositoryCredentialsDescription const & other) = default;
        RepositoryCredentialsDescription & operator = (RepositoryCredentialsDescription && other) = default;

        bool operator == (RepositoryCredentialsDescription const & other) const;
        bool operator != (RepositoryCredentialsDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        void clear();

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPOSITORY_CREDENTIAL_DESCRIPTION & fabricCredential) const;

        FABRIC_FIELDS_05(AccountName, Password, IsPasswordEncrypted, Email, Type);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(RepositoryCredentialsDescription::AccountNameParameter, AccountName);
            fields.Field(RepositoryCredentialsDescription::PasswordParameter, Password);
            fields.Field(RepositoryCredentialsDescription::EmailParameter, Email, !Email.empty());
            fields.Field(RepositoryCredentialsDescription::TypeParameter, Type);
        }

    public:
        std::wstring AccountName;
        std::wstring Password;
        std::wstring Email;
        bool IsPasswordEncrypted;
        std::wstring Type;

        static Common::WStringLiteral const AccountNameParameter;
        static Common::WStringLiteral const PasswordParameter;
        static Common::WStringLiteral const EmailParameter;
        static Common::WStringLiteral const TypeParameter;

    private:
        friend struct DigestedCodePackageDescription;
        friend struct ServicePackagePoliciesDescription;
        friend struct ContainerPoliciesDescription;
        void ReadFromXml(Common::XmlReaderUPtr const &);
        Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &);
    };
}
DEFINE_USER_ARRAY_UTILITY(ServiceModel::RepositoryCredentialsDescription);
