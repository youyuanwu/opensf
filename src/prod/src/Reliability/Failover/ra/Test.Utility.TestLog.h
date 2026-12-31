// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>

// Defines for things specific to this test dll
namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace ReliabilityUnitTest
        {
            class TestLog
            {
            public:
                static void WriteError(std::wstring const & msg);
                static void WriteInfo(std::wstring const & msg);
            };
        }
    }
}
