// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class NamePropertyMetadataResult : public NamePropertyMetadata
    {
        DEFAULT_COPY_CONSTRUCTOR(NamePropertyMetadataResult)
        DEFAULT_COPY_ASSIGNMENT(NamePropertyMetadataResult)
    
    public:
        NamePropertyMetadataResult();

        NamePropertyMetadataResult(NamePropertyMetadataResult && other);

        NamePropertyMetadataResult(
            Common::NamingUri const & name,
            NamePropertyMetadata && metadata,
            Common::DateTime lastModifiedUtc,
            FABRIC_SEQUENCE_NUMBER sequenceNumber,
            size_t operationIndex);

        __declspec(property(get=get_LastModifiedUtc)) Common::DateTime LastModifiedUtc;
        __declspec(property(get=get_SequenceNumber)) FABRIC_SEQUENCE_NUMBER SequenceNumber;
        __declspec(property(get=get_Name)) Common::NamingUri const & Name;
        __declspec(property(get=get_OperationIndex)) std::uint32_t OperationIndex;

        inline Common::DateTime get_LastModifiedUtc() const { return lastModifiedUtc_; }
        inline FABRIC_SEQUENCE_NUMBER get_SequenceNumber() const { return sequenceNumber_; }
        inline Common::NamingUri const & get_Name() const { return name_; }
        inline std::uint32_t get_OperationIndex() const { return operationIndex_; }

        void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_NAMED_PROPERTY_METADATA &) const;

        FABRIC_FIELDS_04(lastModifiedUtc_, sequenceNumber_, operationIndex_, name_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(lastModifiedUtc_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        Common::DateTime lastModifiedUtc_;
        FABRIC_SEQUENCE_NUMBER sequenceNumber_;
        std::uint32_t operationIndex_;
        Common::NamingUri name_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            NamePropertyMetadata::json_fields,
            std::tuple{
                "LastModifiedUtcTimestamp", Common::JsonWireMember<&NamePropertyMetadataResult::lastModifiedUtc_>{},
                "SequenceNumber", Common::JsonWireMember<&NamePropertyMetadataResult::sequenceNumber_>{},
                "Parent", Common::JsonWireMember<&NamePropertyMetadataResult::name_>{}});
    };
}

DEFINE_USER_ARRAY_UTILITY(Naming::NamePropertyMetadataResult);
