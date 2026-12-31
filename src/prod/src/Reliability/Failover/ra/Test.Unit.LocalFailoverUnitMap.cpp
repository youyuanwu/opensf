// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.ReaderTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace ReliabilityUnitTest;
using namespace Infrastructure;
using namespace Common;

class TestLocalFailoverUnitMap
{
protected:
    TestLocalFailoverUnitMap() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestLocalFailoverUnitMap() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();
    
    struct AddEntriesResult
    {
        LocalFailoverUnitMapEntrySPtr FMEntry;
        LocalFailoverUnitMapEntrySPtr OtherFTEntry;

        std::vector<EntityEntryBase*> CreateExpectation(bool fmEntry, bool otherEntry) const
        {
            std::vector<EntityEntryBase*> rv;

            if (fmEntry)
            {
                rv.push_back(FMEntry.get());
            }

            if (otherEntry)
            {
                rv.push_back(OtherFTEntry.get());
            }

            return rv;
        }
    };

    class EntryState
    {
	public:
        enum Enum
        {
            NotExisting = 0,
            NullFT = 1,
            HasFTInitial = 2,
            HasFTUpdated = 3,
            Deleted = 4,
        };
    };

    class PersistenceResult
    {
	public:
        enum Enum
        {
            Success,
            Failure
        };
    };

    AddEntriesResult AddEntries(bool addFMEntry, bool addOtherEntry);
    void ExecuteGetAllAndVerifyResult(bool excludeFM, bool fmExpected, bool otherExpected, AddEntriesResult const & addEntryResult);
    void ExecuteGetFMEntriesAndVerifyResult(bool expected, AddEntriesResult const & addEntryResult);

    LocalFailoverUnitMapEntrySPtr GetOrCreate(bool createFlag);
    LocalFailoverUnitMapEntrySPtr GetOrCreate(bool createFlag, std::wstring const & ftShortName);

    InMemoryLocalStore & GetStore();

    static FailoverUnitId GetFTId();
    static FailoverUnitId GetFTId(std::wstring const & ftShortName);
    static std::wstring GetFTShortName();
        
    UnitTestContextUPtr utContext_;
};


bool TestLocalFailoverUnitMap::TestSetup()
{
	utContext_ = UnitTestContext::Create(UnitTestContext::Option::None);
	return true;
}

bool TestLocalFailoverUnitMap::TestCleanup()
{
	return utContext_->Cleanup();
}

TestLocalFailoverUnitMap::AddEntriesResult TestLocalFailoverUnitMap::AddEntries(bool addFMEntry, bool addOtherEntry)
{
    AddEntriesResult result;

    if (addFMEntry)
    {
        result.FMEntry = GetOrCreate(true, L"FM");
    }

    if (addOtherEntry)
    {
        result.OtherFTEntry = GetOrCreate(true, L"SP1");
    }

    return result;
}

template<typename T>
std::vector<T*> ConvertVectorOfSharedPtrToVectorOfPtr(std::vector<std::shared_ptr<T>> const & result)
{
    std::vector<T*> rv;

    for (auto const & it : result)
    {
        rv.push_back(it.get());
    }

    return rv;
}

void TestLocalFailoverUnitMap::ExecuteGetAllAndVerifyResult(bool excludeFM, bool fmExpected, bool otherExpected, AddEntriesResult const & addEntryResult)
{
    auto expectedEntities = addEntryResult.CreateExpectation(fmExpected, otherExpected);

    auto entryResultSPtr = utContext_->LFUM.GetAllFailoverUnitEntries(excludeFM);

    // Do this to not define write to text writer for entity entry
    auto entryResult = ConvertVectorOfSharedPtrToVectorOfPtr(entryResultSPtr);
    
    Verify::Vector<EntityEntryBase*>(entryResult, entryResult);
}

void TestLocalFailoverUnitMap::ExecuteGetFMEntriesAndVerifyResult(bool expected, AddEntriesResult const & addEntryResult)
{
    std::vector<EntityEntryBase*> expectedEntities = addEntryResult.CreateExpectation(expected, false);

    auto result = utContext_->LFUM.GetFMFailoverUnitEntries();
    auto casted = ConvertVectorOfSharedPtrToVectorOfPtr(result);

    Verify::Vector(casted, expectedEntities);
}

FailoverUnitId TestLocalFailoverUnitMap::GetFTId()
{
    return GetFTId(GetFTShortName());
}

FailoverUnitId TestLocalFailoverUnitMap::GetFTId(std::wstring const & shortName)
{
    return StateManagement::Default::GetInstance().LookupFTContext(shortName).FUID;
}
    
std::wstring TestLocalFailoverUnitMap::GetFTShortName()
{
    return L"SP1";
}

LocalFailoverUnitMapEntrySPtr TestLocalFailoverUnitMap::GetOrCreate(bool createFlag)
{
    return GetOrCreate(createFlag, GetFTShortName());
}

LocalFailoverUnitMapEntrySPtr TestLocalFailoverUnitMap::GetOrCreate(bool createFlag, std::wstring const & ftShortName)
{
    return std::dynamic_pointer_cast<LocalFailoverUnitMapEntry>(utContext_->LFUM.GetOrCreateEntityMapEntry(GetFTId(ftShortName), createFlag));
}

namespace Unit
{

namespace TestLocalFailoverUnitMapSuite
{
struct Cases : TestLocalFailoverUnitMap
{
    void GetAllTest_ExcludeFMTrue_OnlyFMEntries();
    void GetAllTest_ExcludeFMTrue_NoEntries();
    void GetAllTest_ExcludeFMTrue_BothEntries();
    void GetAllTest_ExcludeFMTrue_OnlyNonFMEntries();
    void GetAllTest_ExcludeFMFalse_OnlyFMEntries();
    void GetAllTest_ExcludeFMFalse_NoEntries();
    void GetAllTest_ExcludeFMFalse_BothEntries();
    void GetAllTest_ExcludeFMFalse_OnlyNonFMEntries();
    void GetFMEntries_OnlyFM();
    void GetFMEntries_Both();
    void GetFMEntries_None();
    void GetFMEntries_OnlyOtherEntries();
    void GetByOwner_Fmm();
    void GetByOwner_Fm();
};

void Cases::GetAllTest_ExcludeFMTrue_OnlyFMEntries()
{
    auto addResult = AddEntries(true, false);

    ExecuteGetAllAndVerifyResult(true, false, false, addResult);
}

void Cases::GetAllTest_ExcludeFMTrue_NoEntries()
{
    auto addResult = AddEntries(false, false);

    ExecuteGetAllAndVerifyResult(true, false, false, addResult);
}

void Cases::GetAllTest_ExcludeFMTrue_BothEntries()
{
    auto addResult = AddEntries(true, true);

    ExecuteGetAllAndVerifyResult(true, false, true, addResult);
}

void Cases::GetAllTest_ExcludeFMTrue_OnlyNonFMEntries()
{
    auto addResult = AddEntries(false, true);

    ExecuteGetAllAndVerifyResult(true, false, true, addResult);
}

void Cases::GetAllTest_ExcludeFMFalse_OnlyFMEntries()
{
    auto addResult = AddEntries(true, false);

    ExecuteGetAllAndVerifyResult(false, true, false, addResult);
}

void Cases::GetAllTest_ExcludeFMFalse_NoEntries()
{
    auto addResult = AddEntries(false, false);

    ExecuteGetAllAndVerifyResult(false, false, false, addResult);
}

void Cases::GetAllTest_ExcludeFMFalse_BothEntries()
{
    auto addResult = AddEntries(true, true);

    ExecuteGetAllAndVerifyResult(false, true, true, addResult);
}

void Cases::GetAllTest_ExcludeFMFalse_OnlyNonFMEntries()
{
    auto addResult = AddEntries(false, true);

    ExecuteGetAllAndVerifyResult(false, false, true, addResult);
}

void Cases::GetFMEntries_OnlyFM()
{
    auto addResult = AddEntries(true, false);

    ExecuteGetFMEntriesAndVerifyResult(true, addResult);
}

void Cases::GetFMEntries_Both()
{
    auto addResult = AddEntries(true, true);

    ExecuteGetFMEntriesAndVerifyResult(true, addResult);
}

void Cases::GetFMEntries_None()
{
    auto addResult = AddEntries(false, false);

    ExecuteGetFMEntriesAndVerifyResult(false, addResult);
}

void Cases::GetFMEntries_OnlyOtherEntries()
{
    auto addResult = AddEntries(false, true);

    ExecuteGetFMEntriesAndVerifyResult(false, addResult);
}

void Cases::GetByOwner_Fmm()
{
    auto addResult = AddEntries(true, true);

    auto entries = utContext_->LFUM.GetFailoverUnitEntries(*FailoverManagerId::Fmm);
    auto casted = ConvertVectorOfSharedPtrToVectorOfPtr(entries);

    auto expected = addResult.CreateExpectation(true, false);
    Verify::Vector(expected, casted);
}

void Cases::GetByOwner_Fm()
{
    auto addResult = AddEntries(true, true);

    auto entries = utContext_->LFUM.GetFailoverUnitEntries(*FailoverManagerId::Fm);
    auto casted = ConvertVectorOfSharedPtrToVectorOfPtr(entries);

    auto expected = addResult.CreateExpectation(false, true);
    Verify::Vector(expected, casted);
}

static const boost::ut::suite<"Unit/TestLocalFailoverUnitMapSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMTrue_OnlyFMEntries"_test = [] { Cases().GetAllTest_ExcludeFMTrue_OnlyFMEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMTrue_NoEntries"_test = [] { Cases().GetAllTest_ExcludeFMTrue_NoEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMTrue_BothEntries"_test = [] { Cases().GetAllTest_ExcludeFMTrue_BothEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMTrue_OnlyNonFMEntries"_test = [] { Cases().GetAllTest_ExcludeFMTrue_OnlyNonFMEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMFalse_OnlyFMEntries"_test = [] { Cases().GetAllTest_ExcludeFMFalse_OnlyFMEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMFalse_NoEntries"_test = [] { Cases().GetAllTest_ExcludeFMFalse_NoEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMFalse_BothEntries"_test = [] { Cases().GetAllTest_ExcludeFMFalse_BothEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetAllTest_ExcludeFMFalse_OnlyNonFMEntries"_test = [] { Cases().GetAllTest_ExcludeFMFalse_OnlyNonFMEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetFMEntries_OnlyFM"_test = [] { Cases().GetFMEntries_OnlyFM(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetFMEntries_Both"_test = [] { Cases().GetFMEntries_Both(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetFMEntries_None"_test = [] { Cases().GetFMEntries_None(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetFMEntries_OnlyOtherEntries"_test = [] { Cases().GetFMEntries_OnlyOtherEntries(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetByOwner_Fmm"_test = [] { Cases().GetByOwner_Fmm(); };
    "Unit/TestLocalFailoverUnitMapSuite/GetByOwner_Fm"_test = [] { Cases().GetByOwner_Fm(); };
};
}

}
