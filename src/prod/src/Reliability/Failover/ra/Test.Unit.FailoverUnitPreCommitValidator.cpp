// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.ReaderTypes.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"

import std;
import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestFailoverUnitPreCommitValidator : public TestBase
{
protected:
    TestFailoverUnitPreCommitValidator()
    {
        utContext_ = UnitTestContext::Create(UnitTestContext::Option::TestAssertEnabled);
    }

    ~TestFailoverUnitPreCommitValidator()
    {
        utContext_->Cleanup();
    }

    UnitTestContextUPtr utContext_;
};

namespace Unit
{

namespace TestFailoverUnitPreCommitValidatorSuite
{
struct Cases : TestFailoverUnitPreCommitValidator
{
    void SanityTest();
};

void Cases::SanityTest()
{    
    auto ftContext = Default::GetInstance().SP1_FTContext;
    ftContext.RA = &utContext_->RA;
    auto store = std::make_shared<Storage::InMemoryKeyValueStore>();
    
    auto old = Reader::ReadHelper<FailoverUnitSPtr>(L"C None 000/000/411 1:1 -", ftContext);
    auto entry = std::make_shared<EntityEntry<FailoverUnit>>(ftContext.FUID, store, std::move(old));

    auto current = Reader::ReadHelper<FailoverUnitSPtr>(L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]", ftContext);

    CommitDescription<FailoverUnit> description;
    description.Type.StoreOperationType = Storage::Api::OperationType::Update;
    description.Type.IsInMemoryOperation = true;
    description.Data = current;

    FailoverUnitPreCommitValidator validator;

    Verify::Asserts([&]() { validator.OnPreCommit(entry, description); }, L"pre commit assert");
}

static const boost::ut::suite<"Unit/TestFailoverUnitPreCommitValidatorSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestFailoverUnitPreCommitValidatorSuite/SanityTest"_test = [] { Cases().SanityTest(); };
};
}


}
