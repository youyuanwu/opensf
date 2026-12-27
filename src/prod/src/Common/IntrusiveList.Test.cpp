// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IntrusiveList.h"
#include <windows.h>
#include "Common/StringLiteral.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("IntrusiveListTest");

namespace Common
{
    class IntrusiveListTest
    {
    protected:
        class Item : public LIST_ENTRY
        {
        public:
            Item(char value) : value_(value) {}

            char value() const { return value_; }

            void WriteTo(TextWriter& w, FormatOptions const&) const { w << value(); }

            intrusive::list_entry hook1;
            intrusive::list_entry hook2;

        private:
            char value_;
        };

        typedef intrusive::member_hook<Item, &Item::hook1> Item_Hook1;
        typedef intrusive::member_hook<Item, &Item::hook2> Item_Hook2;

    };

    namespace IntrusiveListTestSuite
    {
    struct Cases : IntrusiveListTest
    {
        void SmokeTest();
        void SwapTest();
    };

    void Cases::SmokeTest()
    {
        intrusive::list<Item> x;
        intrusive::list<Item, Item_Hook1 > y;
        intrusive::list<Item, Item_Hook2 > z;

        Item a('a');
        Item b('b');
        Item c('c');

        x.push_back(&a);
        x.push_back(&b);
        x.push_back(&c);

        y.push_back(&c);
        y.push_back(&b);
        y.push_back(&a);

        z.push_back(&b);
        z.push_back(&a);
        z.push_back(&c);

        Trace.WriteInfo(TraceType, "{0}", x);
        Trace.WriteInfo(TraceType, "{0}", y);
        Trace.WriteInfo(TraceType, "{0}", z);
    }

    void Cases::SwapTest()
    {
        {
            intrusive::list<Item> x;
            intrusive::list<Item> y;

            swap(x, y);
            Trace.WriteInfo(TraceType, "{0}", x);
            Trace.WriteInfo(TraceType, "{0}", y);
            expect(x.empty()) << fatal;
            expect(y.empty()) << fatal;
        }

        Item a('a');
        Item b('b');
        Item c('c');

        {
            intrusive::list<Item> x;
            intrusive::list<Item> y;

            x.push_back(&a);
            x.push_back(&b);
            x.push_back(&c);

            swap(x, y);
            Trace.WriteInfo(TraceType, "{0}", x);
            Trace.WriteInfo(TraceType, "{0}", y);
            expect(x.empty()) << fatal;
            expect(y.pop_front()->value() == 'a') << fatal;
            expect(y.pop_front()->value() == 'b') << fatal;
            expect(y.pop_front()->value() == 'c') << fatal;
        }

        {
            intrusive::list<Item> x;
            intrusive::list<Item> y;

            y.push_back(&a);
            y.push_back(&b);
            y.push_back(&c);

            swap(x, y);
            Trace.WriteInfo(TraceType, "{0}", x);
            Trace.WriteInfo(TraceType, "{0}", y);
            expect(y.empty()) << fatal;
            expect(x.pop_front()->value() == 'a') << fatal;
            expect(x.pop_front()->value() == 'b') << fatal;
            expect(x.pop_front()->value() == 'c') << fatal;
        }

        {
            intrusive::list<Item> x;
            intrusive::list<Item> y;

            x.push_back(&a);
            x.push_back(&b);
            y.push_back(&c);

            swap(x, y);
            Trace.WriteInfo(TraceType, "{0}", x);
            Trace.WriteInfo(TraceType, "{0}", y);
            expect(y.pop_front()->value() == 'a') << fatal;
            expect(y.pop_front()->value() == 'b') << fatal;
            expect(x.pop_front()->value() == 'c') << fatal;
        }
    }

    static const boost::ut::suite<"IntrusiveListTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "IntrusiveListTestSuite/SmokeTest"_test = [] { Cases().SmokeTest(); };
        "IntrusiveListTestSuite/SwapTest"_test = [] { Cases().SwapTest(); };
    };
    }
}
