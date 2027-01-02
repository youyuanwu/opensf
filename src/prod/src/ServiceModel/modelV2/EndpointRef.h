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
        class EndpointRef
            : public ModelType
        {
        public:
            EndpointRef() = default;

            bool operator==(EndpointRef const & other) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(Name)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            FABRIC_FIELDS_01(
                Name);

        public:
            std::wstring Name;

            static constexpr auto json_fields = std::tuple{
                "name", &EndpointRef::Name};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::EndpointRef);
