// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common
{
    class TextWriter;

    namespace PerformanceCounterType
    {
        // Counter type encodings shared by managed initializers and Windows perflib.
        enum Enum
        {
            QueueLength = 0x00450400,
            LargeQueueLength = 0x00450500,
            QueueLength100Ns = 0x00550500,
            QueueLengthObjectTime = QueueLength,
            RawData32 = 0x00010000,
            RawData64 = 0x00010100,
            RawDataHex32 = 0x00000000,
            RawDataHex64 = 0x00000100,
            RateOfCountPerSecond32 = 0x10410400,
            RateOfCountPerSecond64 = 0x10410500,
            RawFraction32 = 0x20020400,
            RawFraction64 = 0x20020500,
            RawBase32 = 0x40030403,
            RawBase64 = 0x40030500,
            SampleFraction = 0x20c20400,
            SampleCounter = 0x00410400,
            SampleBase = 0x40030401,
            AverageTimer32 = 0x30020400,
            AverageBase = 0x40030402,
            AverageCount64 = 0x40020500,
            PercentageActive = 0x20410500,
            PercentageNotActive = 0x21410500,
            PercentageActive100Ns = 0x20510500,
            PercentageNotActive100Ns = 0x21510500,
            ElapsedTime = 0x30240500,
            MultiTimerPercentageActive = 0x22410500,
            MultiTimerPercentageNotActive = 0x23410500,
            MultiTimerPercentageActive100Ns = 0x22510500,
            MultiTimerPercentageNotActive100Ns = 0x23510500,
            MultiTimerBase = 0x42030500,
            Delta32 = 0x00400400,
            Delta64 = 0x00400500,
            ObjectSpecificTimer = 0x20610500,
            PrecisionSystemTimer = 0x20470500,
            PrecisionTimer100Ns = 0x20570500,
            PrecisionObjectSpecificTimer = 0x20670500,
        };

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }
}

