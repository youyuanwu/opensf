// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringResource.h"
#include "inc/resourceids.h"
#include <stddef.h>
#include "Common/CommonConfig.h"
#include "Common/StringLiteral.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    StringLiteral TraceComponent = "StringResourceTest";

    class StringResourceTest
    {
    protected:
        StringResourceTest() { expect(TestReset()) << fatal; }
        ~StringResourceTest() { expect(TestReset()) << fatal; }

        bool TestReset();
    };

    // *****************************************************
    // Example implementation of a string resource component
    // *****************************************************

    // Begin .h
    //

#define TEST_RESOURCE( ResourceProperty, ResourceName ) \
    DEFINE_STRING_RESOURCE( TestResource, ResourceProperty, COMMON, ResourceName ) \

    class TestResource
    {
        DECLARE_SINGLETON_RESOURCE( TestResource )

        TEST_RESOURCE( Reserved1, RESERVED1 )
        TEST_RESOURCE( Reserved2, RESERVED2 )
    };

    //
    // End .h

    // Begin .cpp
    //
    
    DEFINE_SINGLETON_RESOURCE( TestResource )

    //
    // End .cpp

    namespace StringResourceTestSuite
    {
    struct Cases : StringResourceTest
    {
        void BasicGet();
        void BasicGetBufferIncrease();
        void BasicGetTruncation();
        void BasicGetInvalid();
        void ResourceComponent();
        void ResourceComponentBufferIncrease();
        void ResourceComponentTruncation();
    };

    void Cases::BasicGet()
    {
        auto id1 = IDS_COMMON_RESERVED1;
        auto id2 = IDS_COMMON_RESERVED2;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", StringResource::Get(id1));
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", StringResource::Get(id2));

        expect(!StringResource::Get(id1).empty()) << fatal;
        expect(!StringResource::Get(id2).empty()) << fatal;

        expect(StringResource::Get(id1) != StringResource::Get(id2)) << fatal;
    }

    void Cases::BasicGetBufferIncrease()
    {
        CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars = 2;
        CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars = 128;

        auto id1 = IDS_COMMON_RESERVED1;
        auto id2 = IDS_COMMON_RESERVED2;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", StringResource::Get(id1));
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", StringResource::Get(id2));

        expect(!StringResource::Get(id1).empty()) << fatal;
        expect(!StringResource::Get(id2).empty()) << fatal;

        expect(StringResource::Get(id1).size() > static_cast<std::size_t>(CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars)) << fatal;
        expect(StringResource::Get(id2).size() > static_cast<std::size_t>(CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars)) << fatal;

        expect(StringResource::Get(id1).size() < static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars)) << fatal;
        expect(StringResource::Get(id2).size() < static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars)) << fatal;

        expect(StringResource::Get(id1) != StringResource::Get(id2)) << fatal;
    }

    void Cases::BasicGetTruncation()
    {
        CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars = 2;
        CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars = 16;

        auto id1 = IDS_COMMON_RESERVED1;
        auto id2 = IDS_COMMON_RESERVED2;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", StringResource::Get(id1));
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", StringResource::Get(id2));

        expect(StringResource::Get(id1).size() == static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars - 1)) << fatal;
        expect(StringResource::Get(id2).size() == static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars - 1)) << fatal;

        expect(StringResource::Get(id1) != StringResource::Get(id2)) << fatal;
    }

    void Cases::BasicGetInvalid()
    {
        auto id1 = 0;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", StringResource::Get(id1));

        expect(StringResource::Get(id1).empty()) << fatal;
    }

    void Cases::ResourceComponent()
    {
        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", TestResource::GetResources().Reserved1);
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", TestResource::GetResources().Reserved2);

        expect(!TestResource::GetResources().Reserved1.empty()) << fatal;
        expect(!TestResource::GetResources().Reserved2.empty()) << fatal;

        expect(TestResource::GetResources().Reserved1 != TestResource::GetResources().Reserved2) << fatal;
    }

    void Cases::ResourceComponentBufferIncrease()
    {
        CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars = 2;
        CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars = 128;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", TestResource::GetResources().Reserved1);
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", TestResource::GetResources().Reserved2);

        expect(!TestResource::GetResources().Reserved1.empty()) << fatal;
        expect(!TestResource::GetResources().Reserved2.empty()) << fatal;

        expect(TestResource::GetResources().Reserved1.size() > static_cast<std::size_t>(CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars)) << fatal;
        expect(TestResource::GetResources().Reserved2.size() > static_cast<std::size_t>(CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars)) << fatal;

        expect(TestResource::GetResources().Reserved1.size() < static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars)) << fatal;
        expect(TestResource::GetResources().Reserved2.size() < static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars)) << fatal;

        expect(TestResource::GetResources().Reserved1 != TestResource::GetResources().Reserved2) << fatal;
    }

    void Cases::ResourceComponentTruncation()
    {
        CommonConfig::GetConfig().MinResourceStringBufferSizeInWChars = 2;
        CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars = 16;

        Trace.WriteWarning(TraceComponent, "Value 1: '{0}'", TestResource::GetResources().Reserved1);
        Trace.WriteWarning(TraceComponent, "Value 2: '{0}'", TestResource::GetResources().Reserved2);

        expect(TestResource::GetResources().Reserved1.size() == static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars - 1)) << fatal;
        expect(TestResource::GetResources().Reserved2.size() == static_cast<std::size_t>(CommonConfig::GetConfig().MaxResourceStringBufferSizeInWChars - 1)) << fatal;

        expect(TestResource::GetResources().Reserved1 != TestResource::GetResources().Reserved2) << fatal;
    }

    static const boost::ut::suite<"StringResourceTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "StringResourceTestSuite/BasicGet"_test = [] { Cases().BasicGet(); };
        "StringResourceTestSuite/BasicGetBufferIncrease"_test = [] { Cases().BasicGetBufferIncrease(); };
        "StringResourceTestSuite/BasicGetTruncation"_test = [] { Cases().BasicGetTruncation(); };
        "StringResourceTestSuite/BasicGetInvalid"_test = [] { Cases().BasicGetInvalid(); };
        "StringResourceTestSuite/ResourceComponent"_test = [] { Cases().ResourceComponent(); };
        "StringResourceTestSuite/ResourceComponentBufferIncrease"_test = [] { Cases().ResourceComponentBufferIncrease(); };
        "StringResourceTestSuite/ResourceComponentTruncation"_test = [] { Cases().ResourceComponentTruncation(); };
    };
    }

    bool StringResourceTest::TestReset()
    {
        CommonConfig::Test_Reset();
        TestResource::Test_Reset();
        return true;
    }
}
