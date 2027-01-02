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
        class ResourceDescription
            : public ModelType
        {
        public:
            ResourceDescription() = default;

            ResourceDescription(std::wstring const &invalidNameCharacters)
                : invalidNameCharacters_(invalidNameCharacters)
                , Name()
            {
            }

            ResourceDescription(std::wstring const &invalidNameCharacters, std::wstring const &name)
                : invalidNameCharacters_(invalidNameCharacters)
                , Name(name)
            {

            }

            bool operator==(ResourceDescription const & other) const
            {
                return this->Name == other.Name;
            }

            bool operator!=(ResourceDescription const & other) const
            {
                return !(*this == other);
            }

            virtual Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(Name)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_01(Name)

        public:
            std::wstring Name;

        private:
            std::wstring invalidNameCharacters_;

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &ResourceDescription::Name};
        };
    }
}
