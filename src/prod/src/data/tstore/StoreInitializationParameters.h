// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "data/utilities/FileTypes.h"

#define STOREINITPARAM_TAG 'tpIS'

namespace Data
{
    namespace TStore
    {
        class StoreInitializationParameters
            : public Data::Utilities::FileProperties
        {
            K_FORCE_SHARED(StoreInitializationParameters)

        public:
            static ktl::StatusCode Create(
                KAllocator & allocator,
                StoreBehavior storeBehavior,
                bool allowReadableSecondary,
                StoreInitializationParameters::SPtr & result);

            //reserved for fileproperties.h
            static ktl::StatusCode Create(
                KAllocator & allocator,
                StoreInitializationParameters::SPtr & result);

            __declspec(property(get = get_StoreBehavior)) StoreBehavior StoreBehaviorProperty;
            StoreBehavior get_StoreBehavior() const
            {
                return storeBehavior_;
            }

            __declspec(property(get = get_AllowReadableSecondary)) bool AllowReadableSecondary;
            bool get_AllowReadableSecondary() const
            {
                return allowReadableSecondary_;
            }

            __declspec(property(get = get_Version, put= put_Version)) std::uint32_t Version;
            std::uint32_t get_Version() const
            {
                return version_;
            }
            
            void Write(Data::Utilities::BinaryWriter& writer) override;

            //
            // Read the given property value.
            //
            void ReadProperty(
                Data::Utilities::BinaryReader& reader,
                KStringView const& property,
                std::uint32_t valueSize) override;

            Data::Utilities::OperationData::SPtr ToOperationData(KAllocator& allocator);

            static StoreInitializationParameters::SPtr FromOperationData(
                KAllocator & allocator,
                Data::Utilities::OperationData const & initializationContext);

        private:

            void put_Version(std::uint32_t version)
            {
                version_ = version;
            }

            StoreInitializationParameters(
                StoreBehavior storeBehavior,
                bool allowReadableSecondary);

            static const std::uint32_t SerializationVersion = 1;

            KStringView storeBehaviorPropertyName_ = L"behavior";
            KStringView allowReadableSecondaryPropertyName_ = L"readablesecondary";
            std::uint32_t version_;
            StoreBehavior storeBehavior_;
            bool allowReadableSecondary_;
        };
    }
}
