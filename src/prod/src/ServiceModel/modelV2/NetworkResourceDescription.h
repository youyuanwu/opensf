// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class NetworkProperties
            : public ModelType
        {
        public:
            NetworkProperties() = default;

            NetworkProperties(std::wstring const & networkAddressPrefix);

            bool operator==(NetworkProperties const &) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(networkType_, networkAddressPrefix_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(networkType_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(networkAddressPrefix_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void WriteTo(Common::TextWriter &, Common::FormatOptions const &) const;

            std::wstring GetNetworkTypeString() const;

            FABRIC_NETWORK_TYPE networkType_ = FABRIC_NETWORK_TYPE_INVALID;
            std::wstring networkAddressPrefix_;

            static constexpr auto json_fields = std::tuple{
                "kind", Common::JsonWireMember<&NetworkProperties::networkType_>{},
                "networkAddressPrefix", &NetworkProperties::networkAddressPrefix_};
        };

        class NetworkResourceDescription
            : public ResourceDescription
        {
        public:

            NetworkResourceDescription() = default;

            NetworkResourceDescription(std::wstring const & networkName, ServiceModel::NetworkDescription const & networkDescription);

            bool operator==(NetworkResourceDescription const & other) const;

            __declspec(property(get = get_NetworkType)) FABRIC_NETWORK_TYPE const &NetworkType;

            FABRIC_NETWORK_TYPE const& get_NetworkType() const { return Properties.networkType_; }

            __declspec(property(get = get_NetworkAddressPrefix)) std::wstring const &NetworkAddressPrefix;

            std::wstring const& get_NetworkAddressPrefix() const { return Properties.networkAddressPrefix_; }

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void WriteTo(/* [in] */ Common::TextWriter &, Common::FormatOptions const &) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(Properties)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_01(Properties)

        public:
            NetworkProperties Properties;

            static constexpr auto json_fields = std::tuple_cat(ResourceDescription::json_fields, std::tuple{
                "properties", &NetworkResourceDescription::Properties});
        };
    }
}
