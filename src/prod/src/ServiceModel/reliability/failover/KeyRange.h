// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"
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
        KeyRange(int64 lowKeyInclusive, int64 highKeyInclusive) :
            highKeyInclusive_(highKeyInclusive),
            lowKeyInclusive_(lowKeyInclusive)
        {
            ASSERT_IF(highKeyInclusive_ < lowKeyInclusive_, "Invalid key range {0} {1}", lowKeyInclusive, highKeyInclusive);
        }

        __declspec(property(get = get_LowKeyInclusive)) int64 LowKey;
        inline int64 get_LowKeyInclusive() const { return lowKeyInclusive_; }

        __declspec(property(get = get_HighKeyInclusive)) int64 HighKey;
        inline int64 get_HighKeyInclusive() const { return highKeyInclusive_; }

        bool ContainsKey(int64 key) const
        {
            return key >= lowKeyInclusive_ && key <= highKeyInclusive_;
        }

    private:
        int64 lowKeyInclusive_;
        int64 highKeyInclusive_;
    };
}


