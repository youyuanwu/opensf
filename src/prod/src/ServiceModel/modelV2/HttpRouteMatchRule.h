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
        class HttpRouteMatchRule;
        using HttpRouteMatchRuleSPtr = std::shared_ptr<HttpRouteMatchRule>;

        class HttpRouteMatchRule
            : public ModelType
        {
        public:
            __declspec(property(get = get_RouteMatchPath)) HttpRouteMatchPath const & RouteMatchPath;
            HttpRouteMatchPath const & get_RouteMatchPath() const { return routeMatchPath_; }

            __declspec(property(get = get_Headers)) std::vector<HttpRouteMatchHeader> const & Headers;
            std::vector<HttpRouteMatchHeader> const & get_Headers() const { return routeMatchHeaders_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(routeMatchPath_, routeMatchHeaders_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(routeMatchPath_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(routeMatchHeaders_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void WriteTo(Common::TextWriter &, Common::FormatOptions const &) const
            {
                return;
            }

            HttpRouteMatchPath routeMatchPath_;
            std::vector<HttpRouteMatchHeader> routeMatchHeaders_;

            static constexpr auto json_fields = std::tuple{
                "path", &HttpRouteMatchRule::routeMatchPath_,
                "headers", Common::JsonConditionalMember<&HttpRouteMatchRule::routeMatchHeaders_,
                    [](auto const & model) { return !model.routeMatchHeaders_.empty(); }>{}};
        };
    }
}
