//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class ApplicationScopedVolume
        : public ContainerVolumeRef
        {
        public:
            ApplicationScopedVolume() = default;

            bool operator==(ApplicationScopedVolume const & other) const;
            bool operator!=(ApplicationScopedVolume const & other) const;

            __declspec(property(get=get_CreationParameters)) ApplicationScopedVolumeCreationParametersSPtr const & CreationParameters;
            ApplicationScopedVolumeCreationParametersSPtr const & get_CreationParameters() const { return creationParameters_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_CHAIN();
                DYNAMIC_SIZE_ESTIMATION_MEMBER(creationParameters_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const &) const override;

            FABRIC_FIELDS_01(creationParameters_);

        private:
            ApplicationScopedVolumeCreationParametersSPtr creationParameters_;

        public:
            static constexpr auto json_fields = std::tuple_cat(ContainerVolumeRef::json_fields, std::tuple{
                "creationParameters", Common::JsonConditionalMember<&ApplicationScopedVolume::creationParameters_,
                    [](auto const & model) { return model.creationParameters_ != nullptr; }>{}});
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::ApplicationScopedVolume);
