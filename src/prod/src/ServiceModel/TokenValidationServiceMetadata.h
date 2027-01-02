// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class TokenValidationServiceMetadata
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:

        TokenValidationServiceMetadata() {}

        TokenValidationServiceMetadata(
            std::wstring const&metadata,
            std::wstring const& name,
            std::wstring const& dnsName)
            : metadata_(metadata)
            , name_(name)
            , dnsName_(dnsName)
        {
        }

        __declspec(property(get=get_Metadata)) std::wstring const & Metadata;
        __declspec(property(get=get_Name)) std::wstring const & ServiceName;
        __declspec(property(get=get_DnsName)) std::wstring const & ServiceDnsName;

        std::wstring const & get_Metadata() const { return metadata_; }
        std::wstring const & get_DnsName() const { return dnsName_; }
        std::wstring const & get_Name() const { return name_; }

        FABRIC_FIELDS_03(metadata_, name_, dnsName_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::Metadata, metadata_);
            fields.Field(Constants::ServiceName, name_);
            fields.Field(Constants::ServiceDnsName, dnsName_);
        }

    private:

        std::wstring metadata_;
        std::wstring name_;
        std::wstring dnsName_;
    };
}
