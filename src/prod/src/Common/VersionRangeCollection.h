// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <stddef.h>
#include "Common/FabricSerialization.h"
#include "Common/ISizeEstimator.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/VersionRange.h"
#include <limits>

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;

    class VersionRangeCollection 
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
    private:
        VersionRangeCollection(std::vector<VersionRange> &&, std::int64_t initialVersion);

    public:
        VersionRangeCollection(std::int64_t initialVersion = 1);
        VersionRangeCollection(std::int64_t startVersion, std::int64_t endVersion);
        VersionRangeCollection(VersionRangeCollection const& other);

        __declspec (property(get=get_VersionRanges)) std::vector<VersionRange> const& VersionRanges;
        std::vector<VersionRange> const& get_VersionRanges() const { return versionRanges_; }

        __declspec (property(get=get_IsEmpty)) bool IsEmpty;
        bool get_IsEmpty() const { return versionRanges_.empty(); }

        __declspec (property(get=get_EndVersion)) std::int64_t EndVersion;
        std::int64_t get_EndVersion() const;

        __declspec (property(get=get_StartVersion)) std::int64_t StartVersion;
        std::int64_t get_StartVersion() const;

        // Add a VersionRange to the VersionRangeCollection. Merge VersionRanges whenever possible.
        bool AddRange(std::int64_t startVersion, std::int64_t EndVersion);
        bool Add(VersionRange versionRange);

        // Merge with another VersionRangeCollection.
        bool Test_Add(VersionRangeCollection const& versionRangeCollection);

        // This function has been optimized to merge with another (sorted) collection in O(N).
        // Do not use Test_Add() except for testing since it is O(N^2).
        //
        void Merge(VersionRangeCollection const &);

        void Merge(VersionRange const &);

        void Split(std::int64_t endVersion, /* [out] */ VersionRangeCollection & remainder);

        // Remove a specific version
        void Remove(std::int64_t version);

        // Remove a VersionRange from the collection of VersionRanges.
        void Remove(VersionRange const& versionRange);

        // Remove the VersionRanges from the VersionRangeCollection.
        void Test_Remove(VersionRangeCollection const& versionRangeCollection);

        // Functionally equivalent to Test_Remove(VersionRangeCollection const&) but
        // optimized to run in O(N) instead of O(N^2). Keep the original
        // implementation for testing purposes.
        //
        void Remove(VersionRangeCollection const& versionRangeCollection);

        void RemoveFirstRange();

        void Clear();

        void Swap(VersionRangeCollection &&);

        bool Contains(std::int64_t);
        bool Contains(std::int64_t, /* [out] */ std::int64_t & endVersion);

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const;

        static std::string AddField(TraceEvent & traceEvent, std::string const & name);
        void FillEventData(TraceEventContext & context) const;

        FABRIC_FIELDS_01(versionRanges_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(versionRanges_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        void MergeBack(/* [in][out] */ std::vector<VersionRange> &, VersionRange const &);
        bool Contains(std::int64_t, /* [out] */ std::vector<VersionRange>::iterator &);
        void Remove(
            VersionRange const & rangeToCheck,
            VersionRange const & rangeToRemove,
            /* [out] */ std::unique_ptr<VersionRange> & rangeToKeep,
            /* [out] */ std::unique_ptr<VersionRange> & rangeRemainder,
            /* [out] */ bool & advanceRangeToCheck,
            /* [out] */ bool & advanceRangeToRemove);

        std::vector<VersionRange> versionRanges_;
        std::int64_t initialVersion_;
    };

    typedef std::shared_ptr<VersionRangeCollection> VersionRangeCollectionSPtr;
}
