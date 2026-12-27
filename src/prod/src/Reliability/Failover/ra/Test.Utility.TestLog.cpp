//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include <string>
#include "Test.Utility.TestLog.h"

import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

void TestLog::WriteError(std::wstring const & msg)
{
    Trace.WriteError("Test", "{0}", msg);
    boost::ut::expect(false) << formatString(msg) << boost::ut::fatal;
}

void TestLog::WriteInfo(std::wstring const & msg)
{
    Trace.WriteInfo("Test", "{0}", msg);
}