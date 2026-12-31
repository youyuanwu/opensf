// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FileConfigStore.h"
#include "Common/AssertWF.h"
#include "Common/StringCollection.h"
#include "Common/StringLiteral.h"
//#include "WexTestClass.h"
#include "Common/Config.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("FileConfigStoreTest");

using namespace Common;

//namespace Common
//{
    using std::string;
    using std::wstring;
    using std::for_each;

//    namespace 
//    {
        static void PrintStringCollection(StringCollection const & coll, wstring const & header)
        {
            Trace.WriteInfo(TraceType, "{0}:", header);
            for_each(coll.begin(), coll.end(), [](wstring const & elem) { Trace.WriteInfo(TraceType, "\t\"{0}\"", elem); });
        }

        static void CheckStringCollectionsEquality(StringCollection & coll1, StringCollection & coll2)
        {
            sort(coll1.begin(), coll1.end());
            sort(coll2.begin(), coll2.end());
            expect(coll1 == coll2) << fatal;
        }

        static const wstring section1 = L"SimpleSection";
        static const wstring section2 = L"Header/Section1";
        static const wstring section3 = L"Header/Section2";
        static const wstring header = L"header";
//    }

    // Tests FileConfigStore
    // For simplicity, it reads the config content from strings
    // Config tests load the config content from files.
    class TestFileConfigStore //: public WEX::TestClass<TestFileConfigStore>
    {
    public:
        //TEST_CLASS(TestFileConfigStore)

            //TEST_METHOD(TestLoadGetSectionsAndKeys)
            //TEST_METHOD(TestRead)
            //TEST_METHOD(BadConfig_IncorrectSectionName)
            //TEST_METHOD(BadConfig_IncompleteSectionName)
            //TEST_METHOD(BadConfig_TwoValuesPerRow)
            //TEST_METHOD(BadConfig_KeyValueOutsideSection)
            //TEST_METHOD(BadConfig_NoKeyValueDefined)
            //TEST_METHOD(BadConfig_Empty)
    };


    namespace Common
    {
    struct Cases : TestFileConfigStore
    {
        void TestLoadGetSectionsAndKeys();
        void TestRead();
        void BadConfig_IncorrectSectionName();
        void BadConfig_IncompleteSectionName();
        void BadConfig_TwoValuesPerRow();
        void BadConfig_KeyValueOutsideSection();
        void BadConfig_NoKeyValueDefined();
        void BadConfig_Empty();
    };

    void Cases::TestLoadGetSectionsAndKeys()
    //void TestFileConfigStore::TestLoadGetSectionsAndKeys()
    {
        // Read the config file with the following content:
        wstring input = L"[SimpleSection]\r\n"
            L"   intKey = 1453\r\n"
            L"   stringKey=this is my long string key\r\n"
            L"   stringCollKey=First,second,last\r\n"
            L"   boolKey=true\r\n"
            L"\r\n"
            L"[Header/Section1]\r\n"
            L"   commonKey1 = value1\r\n"
            L"   commonKey2 = 160\r\n"
            L"[Header/Section2]\r\n"
            L"   commonKey1 = value1\r\n"
            L"   commonKey2 = 322\r\n"
            L"\r\n";

        FileConfigStore config(input, true);

        // Check that config has the correct sections
        StringCollection sections;
        config.GetSections(sections, L"");

        StringCollection desiredSections;
        desiredSections.push_back(section1);
        desiredSections.push_back(section2);
        desiredSections.push_back(section3);

        PrintStringCollection(sections, L"Parsed sections");
        CheckStringCollectionsEquality(desiredSections, sections);

        // Check that each section has the desired keys
        StringCollection keys;
        config.GetKeys(section1, keys, L"");

        StringCollection desiredKeys;
        desiredKeys.push_back(L"intKey");
        desiredKeys.push_back(L"stringKey");
        desiredKeys.push_back(L"stringCollKey");
        desiredKeys.push_back(L"boolKey");

        PrintStringCollection(keys, L"Parsed keys for section1");
        CheckStringCollectionsEquality(desiredKeys, keys);

        // The last 2 sections have the same keys
        desiredKeys.clear();
        desiredKeys.push_back(L"commonKey1");
        desiredKeys.push_back(L"commonKey2");

        keys.clear();
        config.GetKeys(section2, keys, L"");
        PrintStringCollection(keys, L"Parsed keys for section2");
        CheckStringCollectionsEquality(desiredKeys, keys);

        keys.clear();
        config.GetKeys(section3, keys, L"");
        PrintStringCollection(keys, L"Parsed keys for section3");
        CheckStringCollectionsEquality(desiredKeys, keys);

        // Check get sections that match a certain condition
        sections.clear();
        config.GetSections(sections, header);
        StringCollection desiredHeaders;
        desiredHeaders.push_back(section2);
        desiredHeaders.push_back(section3);
        PrintStringCollection(sections, L"Sections that match *header*");
        CheckStringCollectionsEquality(desiredHeaders, sections);
    }

    void Cases::TestRead()
    //void TestFileConfigStore::TestRead()
    {
        wstring input = L"[SimpleSection]\r\n"
            L"   stringKey=this is my long string key\r\n";

        FileConfigStore store(input, true);

        // Read existent/non-existent string key
        bool isEncrypted;
        wstring stringResult = store.ReadString(section1,  L"stringKey", isEncrypted);
        ASSERT_IF(isEncrypted, "FileConfigStore does not support encrypted values");
        
        expect(stringResult == L"this is my long string key") << fatal;
        
        stringResult = store.ReadString(section1,  L"stringKey-nonExistent", isEncrypted);
        ASSERT_IF(isEncrypted, "FileConfigStore does not support encrypted values");

        expect(stringResult.empty()) << fatal;
    }

    void Cases::BadConfig_IncorrectSectionName()
    //void TestFileConfigStore::BadConfig_IncorrectSectionName()
    {
        wstring badInput = L"[Se[ctio[n1] ; too many [ inside section name \r\n"
            L"   key = value";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore config(badInput, true); })) << fatal;
    }

    void Cases::BadConfig_IncompleteSectionName()
    //void TestFileConfigStore::BadConfig_IncompleteSectionName()
    {
        wstring badInput = L"[Section1]\r\n"
            L"   key1=value1\r\n"
            L"[Section2 ; missing ] to close section\r\n"
            L"   key2 = value2";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore config(badInput, true); })) << fatal;
    }

    void Cases::BadConfig_TwoValuesPerRow()
    //void TestFileConfigStore::BadConfig_TwoValuesPerRow()
    {
        wstring badInput = 
            L"[Section1]\r\n"
            L"   key1=value1=value2 ; error because we have 2 = on the same line";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore config(badInput, true); })) << fatal;
    }

    void Cases::BadConfig_KeyValueOutsideSection()
    //void TestFileConfigStore::BadConfig_KeyValueOutsideSection()
    {
        wstring badInput = L"key1=value1 ; error, keys defined outside a section\r\n"
            L"key2 = value2";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore config(badInput, true); })) << fatal;
    }

    void Cases::BadConfig_NoKeyValueDefined()
    //void TestFileConfigStore::BadConfig_NoKeyValueDefined()
    {
        wstring badInput = L"[Section]\r\n"
            L"  key1 : value1 ; error, instead of = use :, which is not a valid separator";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore(badInput, true); })) << fatal;
    }

    void Cases::BadConfig_Empty()
    //void TestFileConfigStore::BadConfig_Empty()
    {
        wstring badInput = L"[Section]\r\n"
            L"  =EmptyKey; error, no key name is defined";

        // This should throw because the config file is not valid
        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { FileConfigStore config(badInput, true); })) << fatal;
    }

    static const boost::ut::suite<"Common"> tests = []
    {
        using boost::ut::operator""_test;
        "Common/TestLoadGetSectionsAndKeys"_test = [] { Cases().TestLoadGetSectionsAndKeys(); };
        "Common/TestRead"_test = [] { Cases().TestRead(); };
        "Common/BadConfig_IncorrectSectionName"_test = [] { Cases().BadConfig_IncorrectSectionName(); };
        "Common/BadConfig_IncompleteSectionName"_test = [] { Cases().BadConfig_IncompleteSectionName(); };
        "Common/BadConfig_TwoValuesPerRow"_test = [] { Cases().BadConfig_TwoValuesPerRow(); };
        "Common/BadConfig_KeyValueOutsideSection"_test = [] { Cases().BadConfig_KeyValueOutsideSection(); };
        "Common/BadConfig_NoKeyValueDefined"_test = [] { Cases().BadConfig_NoKeyValueDefined(); };
        "Common/BadConfig_Empty"_test = [] { Cases().BadConfig_Empty(); };
    };
    }
//}
