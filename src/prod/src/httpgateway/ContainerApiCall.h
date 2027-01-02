// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace HttpGateway
{
    class ContainerApiCall: public Common::IFabricJsonSerializable
    {
        public:
            std::wstring const& HttpVerb() const { return httpVerb_; }
            std::wstring const& UriPath() const { return uriPath_; }
            std::wstring const & ContentType() const { return contentType_; }
            std::wstring const& RequestBody() const { return requestBody_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::wstring httpVerb_;
            std::wstring uriPath_;
            std::wstring contentType_;
            std::wstring requestBody_;

        public:
            static constexpr auto json_fields = std::tuple{
                "HttpVerb", Common::JsonConditionalMember<&ContainerApiCall::httpVerb_,
                    [](auto const & model) { return !model.httpVerb_.empty(); }>{},
                "UriPath", &ContainerApiCall::uriPath_,
                "Content-Type", Common::JsonConditionalMember<&ContainerApiCall::contentType_,
                    [](auto const & model) { return !model.contentType_.empty() && !model.requestBody_.empty(); }>{},
                "Body", Common::JsonConditionalMember<&ContainerApiCall::requestBody_,
                    [](auto const & model) { return !model.requestBody_.empty(); }>{}};
    };
}
