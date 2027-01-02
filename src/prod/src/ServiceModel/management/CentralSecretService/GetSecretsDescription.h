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
        class GetSecretsDescription
            : public SecretReferencesDescription
        {
        public:
            GetSecretsDescription();
            GetSecretsDescription(std::vector<SecretReference> const & secretReferences, bool includeValue);
            ~GetSecretsDescription();

            __declspec(property(get = get_IncludeValue)) bool const & IncludeValue;
            bool const & get_IncludeValue() const { return includeValue_; }

            Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SECRET_REFERENCE_LIST const * secretReferenceList, /* [in] */ unsigned char includeValue);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SECRET_REFERENCE_LIST & secretReferenceList, /* [out] */ unsigned char & includeValue) const;
            
            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_01(
                includeValue_)
        private:
            bool includeValue_;

        public:
            static constexpr auto json_fields = std::tuple_cat(SecretReferencesDescription::json_fields, std::tuple{
                "IncludeValue", &GetSecretsDescription::includeValue_});
        };
    }
}