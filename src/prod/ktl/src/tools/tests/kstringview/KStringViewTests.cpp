/*++

Copyright (c) Microsoft Corporation

Module Name:

    KStringViewTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <cinttypes>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <ktl.h>
#include <ktrace.h>
#include "KStringViewTests.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

KAllocator* g_Allocator = nullptr;

// {77D752E7-213D-406F-848C-A73B3E0A33D2}
static const GUID TestGUID =
{ 0x77d752e7, 0x213d, 0x406f, { 0x84, 0x8c, 0xa7, 0x3b, 0x3e, 0xa, 0x33, 0xd2 } };



// Generate Ansi version of unit tests
#define K$AnsiStringTarget
#include "KStringViewTests.proto.cpp"

// Generate WCHAR version of unit tests
#undef K$AnsiStringTarget
#include "KStringViewTests.proto.cpp"

namespace
{
    const boost::ut::suite<"KStringView"> tests = []
    {
        using boost::ut::operator""_test;
        g_Allocator = &KtlSystem::GlobalNonPagedAllocator();
        "KStringView/CompareEdge"_test = [] { CompareEdgeTests(); };
        "KStringView/CompareEdgeA"_test = [] { CompareEdgeTestsA(); };
        "KStringView/DynReplace"_test = [] { expect(ktl::status::succeeded(DynReplace())); };
        "KStringView/DynReplaceA"_test = [] { expect(ktl::status::succeeded(DynReplaceA())); };
        "KStringView/StripWhitespace"_test = [] { expect(ktl::status::succeeded(StripWhitespace())); };
        "KStringView/StripWhitespaceA"_test = [] { expect(ktl::status::succeeded(StripWhitespaceA())); };
        "KStringView/PrependTests"_test = [] { expect(ktl::status::succeeded(PrependTests())); };
        "KStringView/PrependTestsA"_test = [] { expect(ktl::status::succeeded(PrependTestsA())); };
        "KStringView/KWStringInterop"_test = [] { expect(ktl::status::succeeded(KWStringInterop())); };
        "KStringView/UnencodeEscapeTest"_test = [] { expect(ktl::status::succeeded(UnencodeEscapeTest())); };
        "KStringView/UnencodeEscapeTestA"_test = [] { expect(ktl::status::succeeded(UnencodeEscapeTestA())); };
        "KStringView/ConstructorsTest"_test = [] { expect(ktl::status::succeeded(ConstructorsTest())); };
        "KStringView/ConstructorsTestA"_test = [] { expect(ktl::status::succeeded(ConstructorsTestA())); };
        "KStringView/SearchTests"_test = [] { expect(ktl::status::succeeded(SearchTests())); };
        "KStringView/SearchTestsA"_test = [] { expect(ktl::status::succeeded(SearchTestsA())); };
        "KStringView/InsertRemoveConcat"_test = [] { expect(ktl::status::succeeded(InsertRemoveConcat())); };
        "KStringView/InsertRemoveConcatA"_test = [] { expect(ktl::status::succeeded(InsertRemoveConcatA())); };
        "KStringView/FindAndMatchTest"_test = [] { expect(ktl::status::succeeded(FindAndMatchTest())); };
        "KStringView/FindAndMatchTestA"_test = [] { expect(ktl::status::succeeded(FindAndMatchTestA())); };
        "KStringView/GuidConvert"_test = [] { expect(ktl::status::succeeded(GuidConvert())); };
        "KStringView/GuidConvertA"_test = [] { expect(ktl::status::succeeded(GuidConvertA())); };
        "KStringView/LeftRightSub"_test = [] { expect(ktl::status::succeeded(LeftRightSub())); };
        "KStringView/LeftRightSubA"_test = [] { expect(ktl::status::succeeded(LeftRightSubA())); };
        "KStringView/Conversions"_test = [] { expect(ktl::status::succeeded(Conversions())); };
        "KStringView/ConversionsA"_test = [] { expect(ktl::status::succeeded(ConversionsA())); };
        "KStringView/Conversions2"_test = [] { expect(ktl::status::succeeded(Conversions2())); };
        "KStringView/Conversions2A"_test = [] { expect(ktl::status::succeeded(Conversions2A())); };
        "KStringView/KLocalStringTests"_test = [] { expect(ktl::status::succeeded(KLocalStringTests())); };
        "KStringView/KLocalStringTestsA"_test = [] { expect(ktl::status::succeeded(KLocalStringTestsA())); };
        "KStringView/KDynStringTests"_test = [] { expect(ktl::status::succeeded(KDynStringTests())); };
        "KStringView/KDynStringTestsA"_test = [] { expect(ktl::status::succeeded(KDynStringTestsA())); };
        "KStringView/KStringTests"_test = [] { expect(ktl::status::succeeded(KStringTests())); };
        "KStringView/KStringTestsA"_test = [] { expect(ktl::status::succeeded(KStringTestsA())); };
        "KStringView/KBufferStringTests"_test = [] { expect(ktl::status::succeeded(KBufferStringTests())); };
        "KStringView/KBufferStringTestsA"_test = [] { expect(ktl::status::succeeded(KBufferStringTestsA())); };
        "KStringView/DateConversions"_test = [] { expect(ktl::status::succeeded(DateConversions())); };
        "KStringView/DateConversionsA"_test = [] { expect(ktl::status::succeeded(DateConversionsA())); };
        "KStringView/AnsiConversion"_test = [] { expect(ktl::status::succeeded(AnsiConversion())); };
        "KStringView/SearchAndReplace"_test = [] { expect(ktl::status::succeeded(SearchAndReplace())); };
        "KStringView/SearchAndReplaceA"_test = [] { expect(ktl::status::succeeded(SearchAndReplaceA())); };
        "KStringView/UnicodeStringTest"_test = [] { expect(ktl::status::succeeded(UnicodeStringTest())); };
        "KStringView/MeasureThisTests"_test = [] { expect(ktl::status::succeeded(MeasureThisTests())); };
        "KStringView/MeasureThisTestsA"_test = [] { expect(ktl::status::succeeded(MeasureThisTestsA())); };
    };
}
