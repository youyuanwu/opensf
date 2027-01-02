// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class NamePropertyMetadata 
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
    public:
        NamePropertyMetadata();

        NamePropertyMetadata(NamePropertyMetadata const & other);
        NamePropertyMetadata & operator=(NamePropertyMetadata const & other);

        NamePropertyMetadata(NamePropertyMetadata && other);
        NamePropertyMetadata & operator=(NamePropertyMetadata && other);

        NamePropertyMetadata(
            std::wstring const & propertyName,
            ::FABRIC_PROPERTY_TYPE_ID typeId,
            std::uint32_t sizeInBytes,
            std::wstring const & customTypeId);

        __declspec(property(get=get_PropertyName)) std::wstring const & PropertyName;
        inline std::wstring const & get_PropertyName() const { return propertyName_; }
        
        __declspec(property(get=get_NamePropertyTypeId)) ::FABRIC_PROPERTY_TYPE_ID TypeId;
        inline ::FABRIC_PROPERTY_TYPE_ID get_NamePropertyTypeId() const { return typeId_; }
        
        __declspec(property(get=get_SizeInBytes)) std::uint32_t SizeInBytes;
        inline std::uint32_t get_SizeInBytes() const { return sizeInBytes_; }

        __declspec(property(get=get_CustomTypeId)) std::wstring const & CustomTypeId;
        inline std::wstring const & get_CustomTypeId() const { return customTypeId_; }
        
        FABRIC_FIELDS_04(propertyName_, typeId_, sizeInBytes_, customTypeId_);

        BEGIN_BASE_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(propertyName_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(typeId_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(customTypeId_)
        END_DYNAMIC_SIZE_ESTIMATION()

    protected:
        std::wstring propertyName_;
        ::FABRIC_PROPERTY_TYPE_ID typeId_;
        std::uint32_t sizeInBytes_;
        std::wstring customTypeId_;

    public:
        static constexpr auto json_fields = std::tuple{
            "TypeId", Common::JsonWireMember<&NamePropertyMetadata::typeId_>{},
            "SizeInBytes", Common::JsonWireMember<&NamePropertyMetadata::sizeInBytes_>{},
            "CustomTypeId", &NamePropertyMetadata::customTypeId_};
    };
}
