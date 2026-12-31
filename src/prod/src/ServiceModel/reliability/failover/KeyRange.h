// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/AssertWF.h"
#include "Common/VariableArgument.h"

namespace Reliability
{
    // This class represents a key range for a partition (a lowkey and a highkey)
    // It is not serializable as it is intended to be lightweight and not 
    // incur the overhead of including all the serialization related members and a vtable
    class KeyRange
    {
    public:
        KeyRange(std::int64_t lowKeyInclusive, std::int64_t highKeyInclusive) :
            highKeyInclusive_(highKeyInclusive),
            lowKeyInclusive_(lowKeyInclusive)
        {
            ASSERT_IF(highKeyInclusive_ < lowKeyInclusive_, "Invalid key range {0} {1}", lowKeyInclusive, highKeyInclusive);
        }

        __declspec(property(get = get_LowKeyInclusive)) std::int64_t LowKey;
        inline std::int64_t get_LowKeyInclusive() const { return lowKeyInclusive_; }

        __declspec(property(get = get_HighKeyInclusive)) std::int64_t HighKey;
        inline std::int64_t get_HighKeyInclusive() const { return highKeyInclusive_; }

        bool ContainsKey(std::int64_t key) const
        {
            return key >= lowKeyInclusive_ && key <= highKeyInclusive_;
        }

    private:
        std::int64_t lowKeyInclusive_;
        std::int64_t highKeyInclusive_;
    };
}


