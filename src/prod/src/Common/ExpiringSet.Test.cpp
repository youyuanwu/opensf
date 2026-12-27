// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ExpiringSet.h"
#include <windows.h>

#include <memory>
#include "Common/TimeSpan.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;
using namespace Common;

namespace Common
{
    struct ExpiringSetTestEntry
    {
        ExpiringSetTestEntry(bool completed)
            : Completed(completed)
        {
        }

        bool IsCompleted() const
        {
            return Completed;
        }

        bool Completed;
    };

    class TestExpiringSet
    {
    };

    namespace TestExpiringSetSuite
    {
    struct Cases : TestExpiringSet
    {
        void BasicExpiringSet();
    };

    void Cases::BasicExpiringSet()
    {
        ExpiringSet<int, ExpiringSetTestEntry> set(TimeSpan::FromSeconds(5), 3);

        expect(set.TryAdd(1, true)) << fatal;
        expect(set.TryAdd(3, false)) << fatal;
        expect(!(set.TryAdd(1, false))) << fatal;
        expect(set.TryAdd(2, true)) << fatal;

        set.RemoveExpiredEntries();
        expect(set.size() == 3u) << fatal;

        std::this_thread::sleep_for(std::chrono::seconds(6));
        set.RemoveExpiredEntries();
        expect(set.TryAdd(1, false)) << fatal;
        expect(set.TryAdd(2, true)) << fatal;

        auto it = set.find(3);
        expect(it != set.end()) << fatal;
        it->second.Completed = true;
        set.RemoveExpiredEntries();
        expect(set.find(3) == set.end()) << fatal;

        expect(set.TryAdd(3, false)) << fatal;
        expect(set.TryAdd(4, false)) << fatal;
        expect(set.find(1) != set.end()) << fatal;
        expect(set.find(2) == set.end()) << fatal;
        expect(set.size() == 3u) << fatal;
        expect(!(set.TryAdd(5, false))) << fatal;
    }

    static const boost::ut::suite<"TestExpiringSetSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestExpiringSetSuite/BasicExpiringSet"_test = [] { Cases().BasicExpiringSet(); };
    };
    }
}
