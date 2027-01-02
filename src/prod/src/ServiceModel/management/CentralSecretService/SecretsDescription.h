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
        class SecretsDescription : public ServiceModel::ClientServerMessageBody
        {
            DEFAULT_COPY_CONSTRUCTOR(SecretsDescription)
            DEFAULT_COPY_ASSIGNMENT(SecretsDescription)
            
        public:
            SecretsDescription();
            SecretsDescription(std::vector<Secret> const & secrets);

            __declspec(property(get = get_Secrets)) std::vector<Secret> const & Secrets;
            std::vector<Secret> const & get_Secrets() const { return secrets_; }

            Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SECRET_LIST const * secretList);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SECRET_LIST & secretList) const;
            Common::ErrorCode Validate() const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_01(
                secrets_)
        private:
            std::vector<Secret> secrets_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Secrets", &SecretsDescription::secrets_};
        };
    }
}
