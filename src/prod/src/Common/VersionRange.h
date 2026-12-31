// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/FabricSerialization.h"
#include "Common/ISizeEstimator.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/StringLiteral.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;

    //
    // This class represents the range of lookup version for the service location transfer.
    //
    class VersionRange 
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
    public:
        VersionRange()
        {
        }

        VersionRange(std::int64_t startVersion)
            : startVersion_(startVersion), endVersion_(startVersion + 1)
        {
        }

        VersionRange(std::int64_t startVersion, std::int64_t endVersion)
            : startVersion_(startVersion), endVersion_(endVersion)
        {
            ASSERT_IF(startVersion > endVersion, "StartVersion cannot be greater than EndVersion.");
        }

        // The 'inclusive' start of the version range.
        __declspec (property(get=get_StartVersion)) std::int64_t StartVersion;
        std::int64_t get_StartVersion() const { return startVersion_; }

        // The 'exclusive' end of the version range.
        __declspec (property(get=get_EndVersion)) std::int64_t EndVersion;
        std::int64_t get_EndVersion() const { return endVersion_; }

        __declspec (property(get=get_RangeSize)) std::int64_t RangeSize;
        std::int64_t get_RangeSize() const { return (endVersion_ - startVersion_); }

        void SetStartVersion(std::int64_t value) { startVersion_ = value; }
        void SetEndVersion(std::int64_t value) { endVersion_ = value; }

        bool Contains(std::int64_t version) const
        {
            return (version >= startVersion_ && version < endVersion_);
        }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const;
        void WriteToEtw(std::uint16_t contextSequenceId) const;

        FABRIC_FIELDS_02(startVersion_, endVersion_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::int64_t startVersion_;
        std::int64_t endVersion_;
    };
}

DEFINE_USER_ARRAY_UTILITY(Common::VersionRange);
