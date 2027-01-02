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
        class HttpHostNameConfig;
        using HttpHostNameConfigSPtr = std::shared_ptr<HttpHostNameConfig>;

        class HttpHostNameConfig
            : public ModelType
        {
        public:
            __declspec(property(get = get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            __declspec(property(get = get_Routes)) std::vector<HttpRouteConfig> const & Routes;
            std::vector<HttpRouteConfig> const & get_Routes() const { return routes_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(name_, routes_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(routes_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void WriteTo(Common::TextWriter &, Common::FormatOptions const &) const;

            std::wstring name_;
            std::vector<HttpRouteConfig> routes_;

            static constexpr auto json_fields = std::tuple{
                "name", &HttpHostNameConfig::name_,
                "routes", Common::JsonConditionalMember<&HttpHostNameConfig::routes_,
                    [](auto const & model) { return !model.routes_.empty(); }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::HttpHostNameConfig);
