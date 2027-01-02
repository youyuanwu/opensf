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
        class ContainerEndpointDescription
        : public ModelType
        {
        public:
            ContainerEndpointDescription() = default;

            bool operator==(ContainerEndpointDescription const &) const;

            DEFAULT_MOVE_ASSIGNMENT(ContainerEndpointDescription)
            DEFAULT_MOVE_CONSTRUCTOR(ContainerEndpointDescription)
            DEFAULT_COPY_ASSIGNMENT(ContainerEndpointDescription)
            DEFAULT_COPY_CONSTRUCTOR(ContainerEndpointDescription)

            __declspec(property(get=get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            Common::ErrorCode TryValidate(std::wstring const &traceId) const override;

            FABRIC_FIELDS_02(name_, port_);
            
            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(port_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(useDynamicHostPort_)
            END_DYNAMIC_SIZE_ESTIMATION()

        private:
            std::wstring name_;
            int port_;
            bool useDynamicHostPort_;

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &ContainerEndpointDescription::name_,
                "port", Common::JsonWireMember<&ContainerEndpointDescription::port_>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::ContainerEndpointDescription);
