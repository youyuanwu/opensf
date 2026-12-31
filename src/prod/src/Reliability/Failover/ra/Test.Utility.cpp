// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"
#include <cstdint>
#include "Common/Global.h"
#include "Common/StringUtility.h"
#include "Common/TextTraceWriter.h"
#include "Test.Utility.TestLog.h"
#include "Test.Utility.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace ReliabilityUnitTest;

void ReliabilityUnitTest::BusyWaitUntil(
    std::function<bool ()> processor, 
    std::uint32_t pollTimeoutInMs,
    std::uint32_t waitTimeoutInMs)
{
    DateTime start = DateTime::Now();

    for(;;)
    {
        if (processor())
        {
            return;
        }
        else if ((Common::DateTime::Now() - start) > Common::TimeSpan::FromMilliseconds(waitTimeoutInMs))
        {
            expect(false) << "validation timed out" << fatal;
        }
        else
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(pollTimeoutInMs));
        }
    }
}

void ReliabilityUnitTest::VerifyWithinConfidenceInterval(
    double expected,
    double actual,
    double lowerBoundMultiplier,
    double upperBoundMultiplier
    )
{
    std::wstring text = L"VerifyWithinConfidenceInterval: " + wformatString(expected * lowerBoundMultiplier) + L" <= " + wformatString(actual) + L" <= " + wformatString(expected * upperBoundMultiplier);
    TestLog::WriteInfo(text);
    expect(expected * lowerBoundMultiplier <= actual) << fatal;
    expect(actual <= expected * upperBoundMultiplier) << fatal;
}

std::wstring ReliabilityUnitTest::GetRandomString(std::wstring const & prefix, Random& random)
{
    wchar_t charTable[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};

    // The simplest random string algorithm ever
    // Good enough for our tests
    int length = random.Next(1, 20);

    std::wstring rv;
    for(int i = 0; i < length; i++)
    {
        int index = random.Next(std::size(charTable));
        rv += charTable[index];
    }

    if (!prefix.empty())
    {
        return prefix + L"_" + rv;
    }
    else
    {
        return rv;
    }
}
