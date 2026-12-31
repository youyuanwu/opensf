// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class ConsistencyUnitDescription : public Serialization::FabricSerializable
    {
        DEFAULT_COPY_CONSTRUCTOR(ConsistencyUnitDescription)
        DEFAULT_COPY_ASSIGNMENT(ConsistencyUnitDescription)
        
    public:
        ConsistencyUnitDescription()
            : consistencyUnitId_(), lowKeyInclusive_(0), highKeyInclusive_(0), partitionName_(L""), partitionKind_(FABRIC_SERVICE_PARTITION_KIND_SINGLETON)
        {
        }

        explicit ConsistencyUnitDescription(Common::Guid const & guid)
            : consistencyUnitId_(guid), lowKeyInclusive_(0), highKeyInclusive_(0), partitionName_(L""), partitionKind_(FABRIC_SERVICE_PARTITION_KIND_SINGLETON)
        {
        }

        explicit ConsistencyUnitDescription(Reliability::ConsistencyUnitId const & consistencyUnitId)
            : consistencyUnitId_(consistencyUnitId), lowKeyInclusive_(0), highKeyInclusive_(0), partitionName_(L""), partitionKind_(FABRIC_SERVICE_PARTITION_KIND_SINGLETON)
        {
        }

        ConsistencyUnitDescription(
            Reliability::ConsistencyUnitId const & consistencyUnitId, 
            std::int64_t lowKeyInclusive,
            std::int64_t highKeyExclusive)
            : consistencyUnitId_(consistencyUnitId),
              lowKeyInclusive_(lowKeyInclusive),
              highKeyInclusive_(highKeyExclusive),
              partitionName_(L""),
              partitionKind_(FABRIC_SERVICE_PARTITION_KIND_INT64_RANGE)
        {
        }

        ConsistencyUnitDescription(
            Reliability::ConsistencyUnitId consistencyUnitId, 
            std::wstring const & partitionName)
            : consistencyUnitId_(consistencyUnitId),
              lowKeyInclusive_(0),
              highKeyInclusive_(0),
              partitionName_(partitionName),
              partitionKind_(FABRIC_SERVICE_PARTITION_KIND_NAMED)
        {
        }

        ConsistencyUnitDescription(
            ConsistencyUnitDescription && other)
            : consistencyUnitId_(std::move(other.consistencyUnitId_)),
              lowKeyInclusive_(std::move(other.lowKeyInclusive_)),
              highKeyInclusive_(std::move(other.highKeyInclusive_)),
              partitionName_(std::move(other.partitionName_)),
              partitionKind_(std::move(other.partitionKind_))
        {
        }

        ConsistencyUnitDescription & operator=(ConsistencyUnitDescription && other);

        __declspec(property(get=get_ConsistencyUnitId)) Reliability::ConsistencyUnitId ConsistencyUnitId;
        inline Reliability::ConsistencyUnitId get_ConsistencyUnitId() const { return consistencyUnitId_; }

        __declspec(property(get=get_LowKeyInclusive)) std::int64_t LowKey;
        inline std::int64_t get_LowKeyInclusive() const { return lowKeyInclusive_; }

        __declspec(property(get=get_HighKeyInclusive)) std::int64_t HighKey;
        inline std::int64_t get_HighKeyInclusive() const { return highKeyInclusive_; }
        
        __declspec(property(get=get_PartitionName)) std::wstring const & PartitionName;
        inline std::wstring const & get_PartitionName() const { return partitionName_; }

        __declspec(property(get=get_PartitionKind)) FABRIC_SERVICE_PARTITION_KIND PartitionKind;
        inline FABRIC_SERVICE_PARTITION_KIND get_PartitionKind() const { return partitionKind_; }

        __declspec(property(get = get_KeyRange)) Reliability::KeyRange KeyRange;
        Reliability::KeyRange get_KeyRange() const { return Reliability::KeyRange(lowKeyInclusive_, highKeyInclusive_); }


        static bool CompareForSort(ConsistencyUnitDescription const & left, ConsistencyUnitDescription const & right);

        void WriteTo(/* [in] */ Common::TextWriter& w, Common::FormatOptions const&) const;
        void WriteToEtw(std::uint16_t contextSequenceId) const;

        FABRIC_FIELDS_05(consistencyUnitId_, lowKeyInclusive_, highKeyInclusive_, partitionName_, partitionKind_);

    private:
        Reliability::ConsistencyUnitId consistencyUnitId_;
        std::int64_t lowKeyInclusive_;
        std::int64_t highKeyInclusive_;
        std::wstring partitionName_;
        FABRIC_SERVICE_PARTITION_KIND partitionKind_;
    };
}

DEFINE_USER_ARRAY_UTILITY(Reliability::ConsistencyUnitDescription);
