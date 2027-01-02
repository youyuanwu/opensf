//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class ImageRegistryCredential
        : public ModelType
        {
        public:
            ImageRegistryCredential() = default;

            bool operator==(ImageRegistryCredential const & other) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(containerRegistryServer_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(containerRegistryUserName_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(containerRegistryPassword_)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_03(
                containerRegistryServer_,
                containerRegistryUserName_,
                containerRegistryPassword_)

            Common::ErrorCode TryValidate(std::wstring const &) const override;

        private:
            std::wstring containerRegistryServer_;
            std::wstring containerRegistryUserName_;
            std::wstring containerRegistryPassword_;

        public:
            static constexpr auto json_fields = std::tuple{
                "server", Common::JsonConditionalMember<&ImageRegistryCredential::containerRegistryServer_,
                    [](auto const & model) { return !model.containerRegistryServer_.empty(); }>{},
                "username", Common::JsonConditionalMember<&ImageRegistryCredential::containerRegistryUserName_,
                    [](auto const & model) { return !model.containerRegistryUserName_.empty(); }>{},
                "password", Common::JsonConditionalMember<&ImageRegistryCredential::containerRegistryPassword_,
                    [](auto const & model) { return !model.containerRegistryPassword_.empty(); }>{}};
        };
    }
}
