// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace ClusterManager
    {
        class StoreDataSingleInstanceDeploymentCounter : public Store::StoreData
        {
        public:
            StoreDataSingleInstanceDeploymentCounter();

            __declspec(property(get=get_Value)) std::uint64_t Value;
            std::uint64_t get_Value() const { return value_; }

            virtual ~StoreDataSingleInstanceDeploymentCounter() { }
            virtual std::wstring const & get_Type() const;
            virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            Common::ErrorCode GetComposeDeploymentTypeNameAndVersion(
                Store::StoreTransaction const &,
                /* [out] */ ServiceModelTypeName&,
                /* [out] */ ServiceModelVersion &);

            Common::ErrorCode GetSingleInstanceDeploymentTypeNameAndVersion(
                Store::StoreTransaction const &,
                /* [out] */ ServiceModelTypeName &,
                /* [out] */ ServiceModelVersion &);

            static Common::ErrorCode GetVersionNumber(ServiceModelVersion const &version, std::uint64_t *versionNumber);
            static ServiceModelVersion GenerateServiceModelVersion(std::uint64_t number);

            FABRIC_FIELDS_01(value_);

        protected:
            virtual std::wstring ConstructKey() const override;

        private:
            Common::ErrorCode RefreshAndIncreaseCounter(
                Store::StoreTransaction const &);

            std::uint64_t value_;
        };
    }
}


