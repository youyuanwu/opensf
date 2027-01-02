// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace ResourceManager
    {
        class Claim : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(Claim)
                DEFAULT_COPY_ASSIGNMENT(Claim)
        public:

            Claim() = default;
            Claim(ResourceIdentifier const & resourceId, std::vector<ResourceIdentifier> const & consumerIds);

            __declspec (property(get = get_ResourceId)) ResourceIdentifier const & ResourceId;
            ResourceIdentifier const & get_ResourceId() const { return this->resourceId_; }

            __declspec (property(get = get_ConsumerIds)) std::vector<ResourceIdentifier> const & ConsumerIds;
            std::vector<ResourceIdentifier> const & get_ConsumerIds() const { return this->consumerIds_; }

            bool IsEmpty() const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(
                resourceId_,
                consumerIds_)

        private:
            ResourceIdentifier resourceId_;
            std::vector<ResourceIdentifier> consumerIds_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ResourceId", &Claim::resourceId_,
                "ConsumerIds", &Claim::consumerIds_};
        };
    }
}