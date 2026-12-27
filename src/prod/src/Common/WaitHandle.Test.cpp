// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/WaitHandle.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    namespace TestWaitHandle
    {

    static void AutoResetEventTest()
    {
        AutoResetEvent a(false);

        expect(a.WaitOne(0) == false) << fatal;

        a.Set();
        expect(a.WaitOne(0)) << fatal;

        expect(a.WaitOne(0) == false) << fatal;
    }

    static void ManualResetEventTest()
    {
        ManualResetEvent a(false);

        expect(a.WaitOne(0) == false) << fatal;

        a.Set();
        expect(a.WaitOne(0)) << fatal;
        expect(a.WaitOne(0)) << fatal;

        a.Reset();
        expect(a.WaitOne(0) == false) << fatal;
    }

    static const boost::ut::suite<"TestWaitHandle"> tests = []
    {
        using boost::ut::operator""_test;
        "TestWaitHandle/AutoResetEventTest"_test = AutoResetEventTest;
        "TestWaitHandle/ManualResetEventTest"_test = ManualResetEventTest;
    };
    }
} // end namespace Common
