// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include "Common/FabricSerialization.h"
#include "Common/ISizeEstimator.h"
#include "Common/Serializable.h"
import opensf.common.json;
#include "Common/SizeEstimatorHelper.h"
#include "Common/macro.h"
#include "ServiceModel/Constants.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;
}

namespace Management
{
    namespace FileStoreService
    {
        class StoreFileVersion 
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
            , public Common::ISizeEstimator
        {
            DEFAULT_COPY_CONSTRUCTOR(StoreFileVersion)
        
        public:
            StoreFileVersion();

            StoreFileVersion(
                std::int64_t const epochDataLossNumber,
                std::int64_t const epochConfigurationNumber,
                std::uint64_t const versionNumber);

            StoreFileVersion const & operator = (StoreFileVersion const & other);
            StoreFileVersion const & operator = (StoreFileVersion && other);

            bool operator == (StoreFileVersion const & other) const;
            bool operator != (StoreFileVersion const & other) const;

            __declspec(property(get=get_VersionNumber)) std::uint64_t VersionNumber;
            std::uint64_t get_VersionNumber() const { return versionNumber_; }

            __declspec(property(get=get_EpochDataLossNumber)) std::int64_t const EpochDataLossNumber;
            std::int64_t const get_EpochDataLossNumber() const { return epochDataLossNumber_; }

            __declspec(property(get = get_EpochConfigurationNumber)) std::int64_t const EpochConfigurationNumber;
            std::int64_t const get_EpochConfigurationNumber() const { return epochConfigurationNumber_; }
                        
            std::wstring ToString() const;
            virtual void WriteTo(
                Common::TextWriter & w, 
                Common::FormatOptions const &) const;

            static bool IsStoreFileVersion(std::wstring const & stringValue);

            static StoreFileVersion Default;

            FABRIC_FIELDS_03(
                epochDataLossNumber_, 
                versionNumber_, 
                epochConfigurationNumber_);

            BEGIN_JSON_SERIALIZABLE_PROPERTIES()
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::EpochDataLossNumber, epochDataLossNumber_)
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::VersionNumber, versionNumber_)
                SERIALIZABLE_PROPERTY(ServiceModel::Constants::EpochConfigurationNumber, epochConfigurationNumber_)
            END_JSON_SERIALIZABLE_PROPERTIES()

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(epochDataLossNumber_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(epochConfigurationNumber_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(versionNumber_)
            END_DYNAMIC_SIZE_ESTIMATION()

        private:
            std::int64_t epochDataLossNumber_;
            std::int64_t epochConfigurationNumber_;
            std::uint64_t versionNumber_;
        };
    }
}
