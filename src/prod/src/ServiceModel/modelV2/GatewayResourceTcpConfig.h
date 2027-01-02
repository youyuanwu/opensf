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
        class TcpConfig;
        using TcpConfigSPtr = std::shared_ptr<TcpConfig>;

        class TcpConfig
            : public ModelType
        {
        public:
            __declspec(property(get = get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            __declspec(property(get = get_ListenPort)) unsigned int const & ListenPort;
            unsigned int const & get_ListenPort() const { return listenPort_; }

            __declspec(property(get = get_Destination)) GatewayDestination const & Destination;
            GatewayDestination const & get_Destination() const { return destination_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_03(name_, listenPort_, destination_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(listenPort_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(destination_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void WriteTo(Common::TextWriter &, Common::FormatOptions const &) const;

            Common::ErrorCode FromPublicApi(FABRIC_GATEWAY_RESOURCE_TCP_CONFIG const & publicTcpConfig);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_GATEWAY_RESOURCE_TCP_CONFIG &) const;

            std::wstring name_;
            unsigned int listenPort_;
            GatewayDestination destination_;

            static constexpr auto json_fields = std::tuple{
                "name", &TcpConfig::name_,
                "port", Common::JsonWireMember<&TcpConfig::listenPort_>{},
                "destination", &TcpConfig::destination_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::TcpConfig);