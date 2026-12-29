// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common
{
    class TextWriter;

    namespace PerformanceCounterSetInstanceType
    {
        enum Enum
        {
            Single = 0,
            Multiple = 2,
            GlobalAggregate = 4,
            GlobalAggregateWithHistory = GlobalAggregate | 8,
            MultipleAggregate = GlobalAggregate | Multiple,
            InstanceAggregate = MultipleAggregate | 16
        };

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }
}

