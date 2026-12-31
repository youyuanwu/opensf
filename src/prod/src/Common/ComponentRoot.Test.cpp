// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"
#include <stddef.h>
#include "Common/StringLiteral.h"
#include "Common/TraceTaskCodes.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    Common::StringLiteral const TraceType("ComponentRootTest");

    class ComponentRootTest :  TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    };

    class MockComponentRoot : public ComponentRoot
    {
    public:
        ~MockComponentRoot() { }

        void SetTraceId(std::wstring const & value, std::size_t capacity) { ComponentRoot::SetTraceId(value, capacity); }
        bool TryPutReservedTraceId(std::wstring const & value) { return ComponentRoot::TryPutReservedTraceId(value); }
    };

    namespace ComponentRootTestSuite
    {
    struct Cases : ComponentRootTest
    {
        void TraceIdTest();
    };

    void Cases::TraceIdTest()
    {
        Trace.WriteInfo(TraceType, "*** TraceIdTest");

        auto root = std::make_shared<MockComponentRoot>();

        // Reserve capacity: this will result in memory allocation
        
        std::wstring traceId1(L"TraceId1");
        std::size_t capacity = 32;
        root->SetTraceId(traceId1, capacity);

        std::size_t oldSize = root->TraceId.size();
        std::size_t oldCapacity = root->TraceId.capacity();
        void const * oldAddress = static_cast<void const *>(root->TraceId.c_str());

        expect(traceId1 == root->TraceId) << Common::formatString("{0}, {1}", traceId1, root->TraceId) << fatal;
        expect(oldSize == traceId1.size()) << Common::formatString("{0}, {1}", oldSize, traceId1.size()) << fatal;
        expect(oldCapacity >= capacity) << Common::formatString("{0}, {1}", oldCapacity, capacity) << fatal;

        // Put longer string: should overwrite old string in-place

        std::wstring traceId2(L"LongerTraceId");
        bool success = root->TryPutReservedTraceId(traceId2);
        expect(success) << fatal;

        std::size_t newSize = root->TraceId.size();
        std::size_t newCapacity = root->TraceId.capacity();
        void const * newAddress = static_cast<void const *>(root->TraceId.c_str());

        expect(traceId2 == root->TraceId) << Common::formatString("{0}, {1}", traceId2, root->TraceId) << fatal;
        expect(newSize == traceId2.size()) << Common::formatString("{0}, {1}", newSize, traceId2.size()) << fatal;
        expect(newCapacity == oldCapacity) << Common::formatString("{0}, {1}", newCapacity, oldCapacity) << fatal;
        expect(newAddress == oldAddress) << Common::formatString("{0}, {1}", newAddress, oldAddress) << fatal;

        // Put shorter string: should overwrite old string in-place

        std::wstring traceId3(L"sTraceId");
        success = root->TryPutReservedTraceId(traceId3);
        expect(success) << fatal;

        newSize = root->TraceId.size();
        newCapacity = root->TraceId.capacity();
        newAddress = static_cast<void const *>(root->TraceId.c_str());

        expect(traceId3 == root->TraceId) << Common::formatString("{0}, {1}", traceId3, root->TraceId) << fatal;
        expect(newSize == traceId3.size()) << Common::formatString("{0}, {1}", newSize, traceId3.size()) << fatal;
        expect(newCapacity == oldCapacity) << Common::formatString("{0}, {1}", newCapacity, oldCapacity) << fatal;
        expect(newAddress == oldAddress) << Common::formatString("{0}, {1}", newAddress, oldAddress) << fatal;

        // Put string that is greater than capacity: should fail and leave traceId unchanged

        std::wstring traceId4;
        for (std::size_t ix = 0; ix <= oldCapacity; ++ix)
        {
            traceId4.push_back(L'X');
        }

        success = root->TryPutReservedTraceId(traceId4);
        expect(!(success)) << fatal;

        newSize = root->TraceId.size();
        newCapacity = root->TraceId.capacity();
        newAddress = static_cast<void const *>(root->TraceId.c_str());

        expect(traceId3 == root->TraceId) << Common::formatString("{0}, {1}", traceId3, root->TraceId) << fatal;
        expect(newSize == traceId3.size()) << Common::formatString("{0}, {1}", newSize, traceId3.size()) << fatal;
        expect(newCapacity == oldCapacity) << Common::formatString("{0}, {1}", newCapacity, oldCapacity) << fatal;
        expect(newAddress == oldAddress) << Common::formatString("{0}, {1}", newAddress, oldAddress) << fatal;

        // Put string that is equal to capacity: should succeed

        std::wstring traceId5;
        for (std::size_t ix = 0; ix < oldCapacity; ++ix)
        {
            traceId5.push_back(L'Y');
        }

        success = root->TryPutReservedTraceId(traceId5);
        expect(success) << fatal;

        newSize = root->TraceId.size();
        newCapacity = root->TraceId.capacity();
        newAddress = static_cast<void const *>(root->TraceId.c_str());

        expect(traceId5 == root->TraceId) << Common::formatString("{0}, {1}", traceId5, root->TraceId) << fatal;
        expect(newSize == traceId5.size()) << Common::formatString("{0}, {1}", newSize, traceId5.size()) << fatal;
        expect(newCapacity == oldCapacity) << Common::formatString("{0}, {1}", newCapacity, oldCapacity) << fatal;
        expect(newAddress == oldAddress) << Common::formatString("{0}, {1}", newAddress, oldAddress) << fatal;
    }

    static const boost::ut::suite<"ComponentRootTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ComponentRootTestSuite/TraceIdTest"_test = [] { Cases().TraceIdTest(); };
    };
    }
}
