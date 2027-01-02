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
        class SecretReferencesDescription : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(SecretReferencesDescription)
            DEFAULT_COPY_ASSIGNMENT(SecretReferencesDescription)

        public:

            SecretReferencesDescription();
            SecretReferencesDescription(std::vector<SecretReference> const & references);

            __declspec(property(get = get_SecretReferences)) std::vector<SecretReference> const & SecretReferences;
            std::vector<SecretReference> const & get_SecretReferences() const { return secretReferences_; }

            Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SECRET_REFERENCE_LIST const * referenceList);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SECRET_REFERENCE_LIST & referenceList) const;
            Common::ErrorCode Validate() const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_01(
                secretReferences_)

        private:
            std::vector<SecretReference> secretReferences_;

        public:
            static constexpr auto json_fields = std::tuple{
                "SecretReferences", &SecretReferencesDescription::secretReferences_};
        };
    }
}