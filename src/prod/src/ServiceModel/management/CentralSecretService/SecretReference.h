// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace CentralSecretService
    {
        class SecretReference : public ServiceModel::ClientServerMessageBody
        {
        public:
            SecretReference();
            SecretReference(std::wstring const & name);
            SecretReference(std::wstring const & name, std::wstring const & version);

            __declspec (property(get = get_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }

            __declspec (property(get = get_Version)) std::wstring const & Version;
            std::wstring const & get_Version() const { return version_; }

            Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SECRET_REFERENCE const & reference);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SECRET_REFERENCE & reference) const;
            Common::ErrorCode Validate(bool strict = false, bool asResource = true) const;

            void WriteTo(/* [in] */ Common::TextWriter & writer, Common::FormatOptions const & options) const;

            std::wstring ToResourceName() const;

            static Common::ErrorCode FromResourceName(
                /* [in] */ std::wstring const & resourceName,
                /* [out] */ SecretReference & secretRef);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(
                name_,
                version_)
        private:
            std::wstring name_;
            std::wstring version_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Name", &SecretReference::name_,
                "Version", Common::JsonConditionalMember<&SecretReference::version_,
                    [](auto const & model) { return !model.version_.empty(); }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::CentralSecretService::SecretReference)