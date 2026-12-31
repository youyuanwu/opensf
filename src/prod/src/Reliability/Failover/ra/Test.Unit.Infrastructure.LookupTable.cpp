// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.ra.infrastructure;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

enum Enum
{
    A,
    B,
    C,
    Count = 3
};

typedef LookupTableBuilder<Enum, Count> LookupTableBuilderType;
typedef LookupTable<Enum, Count> LookupTableType;

class LookupTableTest : public TestBase
{
protected:
    void TestSetup(bool defaultValue)
    {
        builder_ = std::make_unique<LookupTableBuilderType>(defaultValue);
    }

    void Build()
    {
        lookupTable_ = std::make_unique<LookupTableType>(builder_->CreateTable());
    }

    void Verify(std::initializer_list<char> expected)
    {
        Verify::AreEqual(Count * Count, expected.size(), L"Size is incorrect");
        int row = 0;
        int col = 0;
        
        for (auto const & it : expected)
        {
            std::wstring msg = wformatString("Element {0}. Row {1}. Column {2}", it, row, col);

            bool actual = false;
            bool didAssert = false;

            try
            {
                actual = lookupTable_->Lookup(static_cast<Enum>(row), static_cast<Enum>(col));
            }
            catch (const std::system_error &)
            {
                didAssert = true;
            }

            if (it == 'i')
            {
                Verify::IsTrue(didAssert, L"Did not assert. " + msg);
            }
            else 
            {
                bool expectedLookupTableValue = it == 't';
                Verify::IsTrue(!didAssert, L"Assert. " + msg);
                Verify::AreEqual(expectedLookupTableValue, actual, msg);
            }

            col++;
            if (col == 3)
            {
                col = 0;
                row++;
            }
        }
    }
    
    void BuildAndVerify(std::initializer_list<char> expected)
    {
        Build();

        Verify(expected);
    }

    std::unique_ptr<LookupTableType> lookupTable_;
    std::unique_ptr<LookupTableBuilderType> builder_;
};

namespace Unit
{

namespace LookupTableTestSuite
{
struct Cases : LookupTableTest
{
    void InitialConstructionWorks();
    void InitialConstructionWorksNegative();
    void MarkInvalid();
    void MarkSingleValueInvalid();
    void MarkTrue();
    void MarkTrueComplement();
    void MarkFalse();
    void MarkFalseComplement();
};

void Cases::InitialConstructionWorks()
{
    TestSetup(true);

    BuildAndVerify(
    {
        't', 't', 't',
        't', 't', 't',
        't', 't', 't'
    });
}

void Cases::InitialConstructionWorksNegative()
{
    TestSetup(false);

    BuildAndVerify(
    {
        'f', 'f', 'f',
        'f', 'f', 'f',
        'f', 'f', 'f'
    });
}

void Cases::MarkInvalid()
{
    TestSetup(false);

    builder_->MarkInvalid({ B, C });

    BuildAndVerify(
    {
        'f', 'i', 'i',
        'i', 'i', 'i',
        'i', 'i', 'i'
    });
}

void Cases::MarkSingleValueInvalid()
{
    TestSetup(false);

    builder_->MarkInvalid({ A });

    BuildAndVerify(
    {
        'i', 'i', 'i',
        'i', 'f', 'f',
        'i', 'f', 'f'
    });
}

void Cases::MarkTrue()
{
    TestSetup(false);

    builder_->MarkTrue(B, C);

    BuildAndVerify(
    {
        'f', 'f', 'f',
        'f', 'f', 't',
        'f', 'f', 'f'
    });
}

void Cases::MarkTrueComplement()
{
    TestSetup(false);

    builder_->MarkTrue(C, B);

    BuildAndVerify(
    {
        'f', 'f', 'f',
        'f', 'f', 'f',
        'f', 't', 'f'
    });
}

void Cases::MarkFalse()
{
    TestSetup(true);

    builder_->MarkFalse(B, C);

    BuildAndVerify(
    {
        't', 't', 't',
        't', 't', 'f',
        't', 't', 't'
    });
}

void Cases::MarkFalseComplement()
{
    TestSetup(true);

    builder_->MarkFalse(C, B);

    BuildAndVerify(
    {
        't', 't', 't',
        't', 't', 't',
        't', 'f', 't'
    });
}

static const boost::ut::suite<"Unit/LookupTableTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/LookupTableTestSuite/InitialConstructionWorks"_test = [] { Cases().InitialConstructionWorks(); };
    "Unit/LookupTableTestSuite/InitialConstructionWorksNegative"_test = [] { Cases().InitialConstructionWorksNegative(); };
    "Unit/LookupTableTestSuite/MarkInvalid"_test = [] { Cases().MarkInvalid(); };
    "Unit/LookupTableTestSuite/MarkSingleValueInvalid"_test = [] { Cases().MarkSingleValueInvalid(); };
    "Unit/LookupTableTestSuite/MarkTrue"_test = [] { Cases().MarkTrue(); };
    "Unit/LookupTableTestSuite/MarkTrueComplement"_test = [] { Cases().MarkTrueComplement(); };
    "Unit/LookupTableTestSuite/MarkFalse"_test = [] { Cases().MarkFalse(); };
    "Unit/LookupTableTestSuite/MarkFalseComplement"_test = [] { Cases().MarkFalseComplement(); };
};
}

}

