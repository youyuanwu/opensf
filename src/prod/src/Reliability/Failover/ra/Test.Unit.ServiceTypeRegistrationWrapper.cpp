// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.ReaderTypes.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace ServiceModel;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

namespace
{
    const Guid DefaultPartitionId(L"F423D5D9-8339-4D8E-BC3F-003AB06B44FB");
}

class TestServiceTypeRegistrationWrapper
{
protected:
    TestServiceTypeRegistrationWrapper()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestServiceTypeRegistrationWrapper()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void Initialize(bool isSharedActivationContext)
    {
        isSharedActivationContext_ = isSharedActivationContext;

        sd_ = Default::GetInstance().SL1_SP1_STContext.SD;
        sd_.PackageActivationMode = isSharedActivationContext ? ServicePackageActivationMode::SharedProcess : ServicePackageActivationMode::ExclusiveProcess;

        fd_ = FailoverUnitDescription(
            FailoverUnitId(DefaultPartitionId),
            ConsistencyUnitDescription(Default::GetInstance().SP1_FTContext.CUID));

        strWrapper_ = std::make_unique<ServiceTypeRegistrationWrapper>(fd_, sd_);
    }

    void Initialize(bool isSharedActivationContext, RetryableErrorStateName::Enum state, int currentFailureCount, int warningThreshold, int dropThreshold)
    {
        Initialize(isSharedActivationContext);
        SetupRetryableErrorState(state, currentFailureCount, warningThreshold, dropThreshold);
    }

    void SetupIncrementError(ErrorCodeValue::Enum inputError)
    {
        utContext_->Hosting.IncrementApi.SetCompleteSynchronouslyWithError(inputError);
        utContext_->Hosting.ErrorToReturnFromOperation = inputError;
    }

    ErrorCodeValue::Enum AddRegistration()
    {
        return strWrapper_->AddServiceTypeRegistration(CreateRegistration(), utContext_->RA.HostingAdapterObj, *queue_);
    }

    ServiceTypeReadContext const & GetServiceTypeReadContext() const
    {
        return Default::GetInstance().SL1_SP1_STContext;
    }

    Hosting2::ServiceTypeRegistrationSPtr CreateRegistration() const
    {
        return GetServiceTypeReadContext().CreateServiceTypeRegistration(GetServiceTypeReadContext().ServicePackageVersionInstance);
    }

    ServiceModel::ServiceTypeIdentifier CreateServiceTypeId() const
    {
        return sd_.Type;
    }

    ErrorCodeValue::Enum AddRegistrationAndDrain()
    {
        auto rv = AddRegistration();

        Drain();

        return rv;
    }

    void MarkReplicaDownAndDrain()
    {
        strWrapper_->OnReplicaDown(GetHostingAdapter(), *queue_);

        Drain();
    }

    void MarkReplicaClosedAndDrain()
    {
        strWrapper_->OnReplicaClosed(GetHostingAdapter(), *queue_);

        Drain();
    }

    void VerifyNoHostingAction() const
    {
        utContext_->Hosting.IncrementApi.VerifyNoCalls();
        utContext_->Hosting.DecrementApi.VerifyNoCalls();
    }

    void VerifyIncrement() const
    {
        VerifyServiceTypeVectorCall(utContext_->Hosting.IncrementApi, L"increment");
    }

    void VerifyDecrement() const
    {
        VerifyServiceTypeVectorCall(utContext_->Hosting.DecrementApi, L"decrement");
    }

    void VerifyServiceTypeVectorCall(HostingStub::IncrementDecrementApiStub const & callList, std::wstring const & tag) const
    {
        auto actual = callList.GetParametersAt(0);
        Verify::AreEqual(CreateServiceTypeId(), actual.ServiceTypeId, wformatString("ST Id {0}", tag));
        Verify::AreEqual(sd_.CreateActivationContext(fd_.FailoverUnitId.Guid), actual.ActivationContext, wformatString("ActivationContext {0}", tag));
    }

    void VerifyCodePackageCountIsZero() const
    {
        Verify::AreEqualLogOnError(true, GetHostingAdapter().ServiceTypeMapObj.IsEmpty, L"Adapter is empty");
    }

    void VerifyCodePackageCountIsOne() const
    {
        Verify::AreEqualLogOnError(false, GetHostingAdapter().ServiceTypeMapObj.IsEmpty, L"Adapter is not empty");
        Verify::AreEqualLogOnError(1, GetHostingAdapter().ServiceTypeMapObj.GetServiceTypeCount(GetServiceTypeReadContext().ServiceTypeId), L"Count");
    }

    void VerifyServiceTypeId(ServiceModel::ServiceTypeIdentifier const & actual) const
    {
        auto expected = CreateServiceTypeId();

        Verify::AreEqualLogOnError(expected, actual, L"ServiceTypeid");        
    }

    void Drain()
    {
        queue_->ExecuteAllActions(L"a", entity_, utContext_->RA);
        queue_ = std::make_unique<StateMachineActionQueue>();
    }

    void Reset()
    {
        utContext_->Hosting.Reset();
    }

    void VerifyPropertiesAreInvalid() const
    {
        Verify::AreEqualLogOnError(L"", strWrapper_->AppHostId, L"AppHostId");
        Verify::AreEqualLogOnError(L"", strWrapper_->RuntimeId, L"RuntimeId");
        Verify::AreEqualLogOnError(false, strWrapper_->IsRuntimeActive, L"IsRuntimeActive");
        Verify::IsTrue(nullptr == strWrapper_->ServiceTypeRegistration, L"STR");
    }

    void VerifyPropertiesAreValid() const
    {
        Verify::IsTrue(L"" != strWrapper_->AppHostId, L"AppHostId");
        Verify::IsTrue(L"" != strWrapper_->RuntimeId, L"RuntimeId");
        Verify::IsTrue(strWrapper_->IsRuntimeActive, L"IsRuntimeActive");
        Verify::IsTrue(nullptr != strWrapper_->ServiceTypeRegistration, L"STR");
    }

    Hosting::HostingAdapter const & GetHostingAdapter() const
    {
        return utContext_->RA.HostingAdapterObj;
    }

    Hosting::HostingAdapter & GetHostingAdapter() 
    {
        return utContext_->RA.HostingAdapterObj;
    }

    void SetupRetryableErrorState(RetryableErrorStateName::Enum state, int currentFailureCount, int warningThreshold, int dropThreshold)
    {
        strWrapper_->RetryableErrorStateObj.Test_Set(state, currentFailureCount);
        strWrapper_->RetryableErrorStateObj.Test_SetThresholds(state, warningThreshold, dropThreshold, INT_MAX, INT_MAX);
    }

    Common::ErrorCode TryGetAndAddServiceTypeRegistration(Hosting2::ServiceTypeRegistrationSPtr const & incomingRegistration, /* [out] */ std::pair<Health::ReplicaHealthEvent::Enum, Health::IHealthDescriptorUPtr> & healthReportInformation)
    {
        ErrorCode rv =  strWrapper_->TryGetAndAddServiceTypeRegistration(incomingRegistration, utContext_->RA.HostingAdapterObj, *queue_, FailoverConfig::GetConfig(), healthReportInformation);
        Drain();
        return rv;
    }

    int GetRetryableErrorStateCurrentFailureCount()
    {
        return strWrapper_->RetryableErrorStateObj.CurrentFailureCount;
    }

    void ValidateFailureCount(int expectedFailureCount)
    {
        int actualFailureCount = GetRetryableErrorStateCurrentFailureCount();
        Verify::AreEqual(expectedFailureCount, actualFailureCount, L"FailureCount should match");
    }

    void ValidateHealthEvent(Health::ReplicaHealthEvent::Enum event, std::pair<Health::ReplicaHealthEvent::Enum, Health::IHealthDescriptorUPtr> & healthReportInformation)
    {
        Verify::AreEqual(event, healthReportInformation.first, L"HealthEvent should match");
    }

    void TryGetAndAddSTRAndVerify(Hosting2::ServiceTypeRegistrationSPtr const & incomingRegistration, Common::ErrorCode expectedError, Health::ReplicaHealthEvent::Enum expectedEvent, int expectedFailureCount, std::wstring const & message)
    {
        auto healthReportInformation = std::make_pair<Health::ReplicaHealthEvent::Enum, Health::IHealthDescriptorUPtr>(Health::ReplicaHealthEvent::OK, std::make_unique<ClearWarningErrorHealthReportDescriptor>());
        auto actualError = TryGetAndAddServiceTypeRegistration(incomingRegistration, healthReportInformation);
        Verify::AreEqualLogOnError(expectedError.ReadValue(), actualError.ReadValue(), message);

        ValidateFailureCount(expectedFailureCount);

        ValidateHealthEvent(expectedEvent, healthReportInformation);
    }

    void ValidationRetryableStateInformation(RetryableErrorStateName::Enum expectedState)
    {
        auto actualState = strWrapper_->RetryableErrorStateObj.CurrentState;
        auto actualFailureCount = strWrapper_->RetryableErrorStateObj.CurrentFailureCount;
        Verify::AreEqualLogOnError(expectedState, actualState, L"RetryableErrorState.CurrentState should mactch");
        Verify::AreEqual(0, actualFailureCount, L"RetryableErrorState.CurrentFailureCount should match");
    }

    std::unique_ptr<StateMachineActionQueue> queue_;
    UnitTestContextUPtr utContext_;
    ServiceDescription sd_;
    FailoverUnitDescription fd_;
    std::unique_ptr<ServiceTypeRegistrationWrapper> strWrapper_;
    bool isSharedActivationContext_;
    EntityEntryBaseSPtr entity_;
    Storage::Api::IKeyValueStoreSPtr store_;
};

bool TestServiceTypeRegistrationWrapper::TestSetup()
{
    store_ = std::make_shared<Storage::InMemoryKeyValueStore>();
    entity_ = std::make_shared<TestEntityEntry>(L"a", store_);
    queue_ = std::make_unique<StateMachineActionQueue>();
    utContext_ = UnitTestContext::Create(UnitTestContext::Option::StubJobQueueManager | UnitTestContext::Option::TestAssertEnabled);
    return true;
}

bool TestServiceTypeRegistrationWrapper::TestCleanup()
{
    Drain();
    queue_->AbandonAllActions(utContext_->RA);
    return utContext_->Cleanup();
}

namespace Unit
{

namespace TestServiceTypeRegistrationWrapperSuite
{
struct Cases : TestServiceTypeRegistrationWrapper
{
    void InitialObjectPropertiesTest();
    void ReplicaDownWithNoRegistrationIsNoOp();
    void ReplicaClosedWithNoRegistrationIsNoOp();
    void AddClosedAndThenReplicaDownWithNoRegistrationIsNoOp();
    void AddClosedAndThenReplicaClosedWithNoRegistrationIsNoOp();
    void AddFromClosedIncrementsServiceTypeRegistration();
    void DuplicateAddDoesNotIncrementAgain();
    void IncrementHasActivationContext();
    void PropertiesAreSetAfterStrIsAdded();
    void DuplicateAddDoesNotUpdateRegistrationAgain();
    void AddCausesHostingEvent();
    void DuplicateAddDoesNotCauseHostingEvent();
    void FailureToIncrementDoesNotChangeAnything();
    void ReplicaDownAfterRegistrationHasBeenAddedDoesNotDecrementUsageCount();
    void ReplicaDownAfterRegistrationDecrementsCodePackageCount();
    void MultipleReplicaDownAfterRegistrationIsNoOp();
    void ReplicaClosedAfterRegistrationDecrementsUsageCount();
    void DecrementHasActivationContext();
    void MultipleReplicaClosedAfterRegistrationIsNoOp();
    void ReplicaClosedAfterReplicaDownDecrementsUsageCount();
    void ReplicaClosedReducesCodePackageCount();
    void MultipleReplicaClosedReducesCodePackageCount();
    void FSRSuccessShouldReturnSucceessAndIncrementCalled();
    void FSRSuccessWithFailureToIncrementShouldReturnRAServiceTypeNotRegistered();
    void FSRSuccessShouldReturnSuccessAndClearWarningReportIfWarningReportAlreadyGenerated();
    void FSRWithRetryableErrorShouldIncreaseFailureCount();
    void FSRWithNonRetryableErrorShouldReturnActualErrorAndFailureCountNoChange();
    void FSRWithRetryableErrorShouldIncreaseFailureCountAndReportWarningIfAtWarningThreshold();
    void FSRWithRetryableErrorShouldIncreaseFailureCountAndNotReportWarningIfBeyondWarningThreshold();
    void FSRWithRetryableErrorShouldIncreaseFailureCountAndReturnActualErrorIfAtDropThreshold();
    void StartCallShouldSetRetryableErrorStateCorrectly();
};

void Cases::InitialObjectPropertiesTest()
{
    Initialize(true);

    VerifyPropertiesAreInvalid();
}

void Cases::ReplicaDownWithNoRegistrationIsNoOp()
{
    Initialize(true);

    MarkReplicaDownAndDrain();

    VerifyNoHostingAction();
    VerifyCodePackageCountIsZero();
}

void Cases::ReplicaClosedWithNoRegistrationIsNoOp()
{
    Initialize(true);

    MarkReplicaClosedAndDrain();

    VerifyNoHostingAction();
    VerifyCodePackageCountIsZero();
}

void Cases::AddClosedAndThenReplicaDownWithNoRegistrationIsNoOp()
{
    Initialize(true);

    AddRegistrationAndDrain();
    MarkReplicaClosedAndDrain();

    Reset();

    MarkReplicaDownAndDrain();

    VerifyNoHostingAction();
    VerifyCodePackageCountIsZero();
}

void Cases::AddClosedAndThenReplicaClosedWithNoRegistrationIsNoOp()
{
    Initialize(true);

    AddRegistrationAndDrain();
    MarkReplicaClosedAndDrain();

    Reset();
    
    MarkReplicaClosedAndDrain();

    VerifyNoHostingAction();
    VerifyCodePackageCountIsZero();
}

void Cases::AddFromClosedIncrementsServiceTypeRegistration()
{
    Initialize(true);

    AddRegistrationAndDrain();

    VerifyIncrement();
}

void Cases::DuplicateAddDoesNotIncrementAgain()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    AddRegistrationAndDrain();

    VerifyNoHostingAction();
}

void Cases::IncrementHasActivationContext()
{
    Initialize(false);

    AddRegistrationAndDrain();

    VerifyIncrement();
}

void Cases::PropertiesAreSetAfterStrIsAdded()
{
    Initialize(true);

    AddRegistrationAndDrain();

    VerifyPropertiesAreValid();
}

void Cases::DuplicateAddDoesNotUpdateRegistrationAgain()
{
    Initialize(true);

    AddRegistrationAndDrain();

    auto initial = strWrapper_->ServiceTypeRegistration;

    AddRegistrationAndDrain();

    Verify::AreEqualLogOnError(initial, strWrapper_->ServiceTypeRegistration, L"STR must not change");
}

void Cases::AddCausesHostingEvent()
{
    Initialize(true);

    AddRegistrationAndDrain();

    VerifyCodePackageCountIsOne();
}

void Cases::DuplicateAddDoesNotCauseHostingEvent()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    AddRegistrationAndDrain();

    VerifyCodePackageCountIsOne();
}

void Cases::FailureToIncrementDoesNotChangeAnything()
{
    Initialize(true);

    auto expectedError = ErrorCodeValue::GlobalLeaseLost;
    SetupIncrementError(expectedError);

    auto actualError = AddRegistrationAndDrain();
    Verify::AreEqualLogOnError(expectedError, actualError, L"AddRegistration should fail");

    VerifyCodePackageCountIsZero();
    VerifyPropertiesAreInvalid();
}

void Cases::ReplicaDownAfterRegistrationHasBeenAddedDoesNotDecrementUsageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaDownAndDrain();

    VerifyNoHostingAction();
}

void Cases::ReplicaDownAfterRegistrationDecrementsCodePackageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaDownAndDrain();

    VerifyCodePackageCountIsZero();
}

void Cases::MultipleReplicaDownAfterRegistrationIsNoOp()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaDownAndDrain();

    Reset();

    MarkReplicaDownAndDrain();

    VerifyCodePackageCountIsZero();
}

void Cases::ReplicaClosedAfterRegistrationDecrementsUsageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyDecrement();
}

void Cases::DecrementHasActivationContext()
{
    Initialize(false);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyDecrement();
}

void Cases::MultipleReplicaClosedAfterRegistrationIsNoOp()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyNoHostingAction();
}

void Cases::ReplicaClosedAfterReplicaDownDecrementsUsageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    MarkReplicaDownAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyDecrement();
}

void Cases::ReplicaClosedReducesCodePackageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyCodePackageCountIsZero();
}

void Cases::MultipleReplicaClosedReducesCodePackageCount()
{
    Initialize(true);

    AddRegistrationAndDrain();

    MarkReplicaClosedAndDrain();

    Reset();

    MarkReplicaClosedAndDrain();

    VerifyCodePackageCountIsZero();
}


void Cases::FSRSuccessShouldReturnSucceessAndIncrementCalled()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 0, 2, 4);

    auto expectedError = ErrorCode(ErrorCodeValue::Success);
    TryGetAndAddSTRAndVerify(CreateRegistration(), expectedError, Health::ReplicaHealthEvent::OK, 0, L"FindServiceTypeRegistration should succeed");

    VerifyIncrement();
}

void Cases::FSRSuccessWithFailureToIncrementShouldReturnRAServiceTypeNotRegistered()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 0, 2, 4);

    auto inputError = ErrorCodeValue::GlobalLeaseLost;
    SetupIncrementError(inputError);
    
    auto expectedError = ErrorCode(ErrorCodeValue::RAServiceTypeNotRegistered);
    TryGetAndAddSTRAndVerify(CreateRegistration(), expectedError, Health::ReplicaHealthEvent::OK, 0, L"FindServiceTypeRegistration should succeed");
}

void Cases::FSRSuccessShouldReturnSuccessAndClearWarningReportIfWarningReportAlreadyGenerated()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 3, 2, INT_MAX);

    auto expectedError = ErrorCode(ErrorCodeValue::Success);
    TryGetAndAddSTRAndVerify(CreateRegistration(), expectedError, Health::ReplicaHealthEvent::ClearServiceTypeRegistrationWarning, 0, L"FindServiceTypeRegistration should succeed");
}


void Cases::FSRWithRetryableErrorShouldIncreaseFailureCount()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 0, 2, 4);

    utContext_->Hosting.AddFindServiceTypeExpectation(GetServiceTypeReadContext(), FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);

    auto expectedError = ErrorCode(ErrorCodeValue::RAServiceTypeNotRegistered);
    TryGetAndAddSTRAndVerify(nullptr, expectedError, Health::ReplicaHealthEvent::OK, 1, L"FindServiceTypeRegistration should fail");
}

void Cases::FSRWithNonRetryableErrorShouldReturnActualErrorAndFailureCountNoChange()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 0, 2, 4);

    utContext_->Hosting.AddFindServiceTypeExpectation(GetServiceTypeReadContext(), FindServiceTypeRegistrationError::CategoryName::FatalErrorForOpen);

    auto expectedError = FindServiceTypeRegistrationError::Create(FindServiceTypeRegistrationError::CategoryName::FatalErrorForOpen);
    TryGetAndAddSTRAndVerify(nullptr, expectedError.get_Error(), Health::ReplicaHealthEvent::OK, 0, L"FindServiceTypeRegistration should fail");
}

void Cases::FSRWithRetryableErrorShouldIncreaseFailureCountAndReportWarningIfAtWarningThreshold()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 1, 2, 4);

    utContext_->Hosting.AddFindServiceTypeExpectation(GetServiceTypeReadContext(), FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);

    auto expectedError = ErrorCode(ErrorCodeValue::RAServiceTypeNotRegistered);
    TryGetAndAddSTRAndVerify(nullptr, expectedError, Health::ReplicaHealthEvent::ServiceTypeRegistrationWarning, 2, L"FindServiceTypeRegistration should fail");
}

void Cases::FSRWithRetryableErrorShouldIncreaseFailureCountAndNotReportWarningIfBeyondWarningThreshold()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 2, 2, 4);

    utContext_->Hosting.AddFindServiceTypeExpectation(GetServiceTypeReadContext(), FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);

    auto expectedError = ErrorCode(ErrorCodeValue::RAServiceTypeNotRegistered);
    TryGetAndAddSTRAndVerify(nullptr, expectedError, Health::ReplicaHealthEvent::OK, 3, L"FindServiceTypeRegistration should fail");
}

void Cases::FSRWithRetryableErrorShouldIncreaseFailureCountAndReturnActualErrorIfAtDropThreshold()
{
    Initialize(true, RetryableErrorStateName::FindServiceRegistrationAtOpen, 3, INT_MAX, 4);

    utContext_->Hosting.AddFindServiceTypeExpectation(GetServiceTypeReadContext(), FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);

    auto expectedError = FindServiceTypeRegistrationError::Create(FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);
    TryGetAndAddSTRAndVerify(nullptr, expectedError.get_Error(), Health::ReplicaHealthEvent::OK, 4, L"FindServiceTypeRegistration should fail");
}

void Cases::StartCallShouldSetRetryableErrorStateCorrectly()
{
    Initialize(true);

    // For replica open
    strWrapper_->Start(Reliability::ReconfigurationAgentComponent::ReplicaStates::InCreate);
    ValidationRetryableStateInformation(RetryableErrorStateName::FindServiceRegistrationAtOpen);

    // For replica reopen
    strWrapper_->Start(Reliability::ReconfigurationAgentComponent::ReplicaStates::StandBy);
    ValidationRetryableStateInformation(RetryableErrorStateName::FindServiceRegistrationAtReopen);

    // For replica close
    strWrapper_->Start(Reliability::ReconfigurationAgentComponent::ReplicaStates::InDrop);
    ValidationRetryableStateInformation(RetryableErrorStateName::FindServiceRegistrationAtDrop);
}

static const boost::ut::suite<"Unit/TestServiceTypeRegistrationWrapperSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestServiceTypeRegistrationWrapperSuite/InitialObjectPropertiesTest"_test = [] { Cases().InitialObjectPropertiesTest(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaDownWithNoRegistrationIsNoOp"_test = [] { Cases().ReplicaDownWithNoRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaClosedWithNoRegistrationIsNoOp"_test = [] { Cases().ReplicaClosedWithNoRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/AddClosedAndThenReplicaDownWithNoRegistrationIsNoOp"_test = [] { Cases().AddClosedAndThenReplicaDownWithNoRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/AddClosedAndThenReplicaClosedWithNoRegistrationIsNoOp"_test = [] { Cases().AddClosedAndThenReplicaClosedWithNoRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/AddFromClosedIncrementsServiceTypeRegistration"_test = [] { Cases().AddFromClosedIncrementsServiceTypeRegistration(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/DuplicateAddDoesNotIncrementAgain"_test = [] { Cases().DuplicateAddDoesNotIncrementAgain(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/IncrementHasActivationContext"_test = [] { Cases().IncrementHasActivationContext(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/PropertiesAreSetAfterStrIsAdded"_test = [] { Cases().PropertiesAreSetAfterStrIsAdded(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/DuplicateAddDoesNotUpdateRegistrationAgain"_test = [] { Cases().DuplicateAddDoesNotUpdateRegistrationAgain(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/AddCausesHostingEvent"_test = [] { Cases().AddCausesHostingEvent(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/DuplicateAddDoesNotCauseHostingEvent"_test = [] { Cases().DuplicateAddDoesNotCauseHostingEvent(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FailureToIncrementDoesNotChangeAnything"_test = [] { Cases().FailureToIncrementDoesNotChangeAnything(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaDownAfterRegistrationHasBeenAddedDoesNotDecrementUsageCount"_test = [] { Cases().ReplicaDownAfterRegistrationHasBeenAddedDoesNotDecrementUsageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaDownAfterRegistrationDecrementsCodePackageCount"_test = [] { Cases().ReplicaDownAfterRegistrationDecrementsCodePackageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/MultipleReplicaDownAfterRegistrationIsNoOp"_test = [] { Cases().MultipleReplicaDownAfterRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaClosedAfterRegistrationDecrementsUsageCount"_test = [] { Cases().ReplicaClosedAfterRegistrationDecrementsUsageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/DecrementHasActivationContext"_test = [] { Cases().DecrementHasActivationContext(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/MultipleReplicaClosedAfterRegistrationIsNoOp"_test = [] { Cases().MultipleReplicaClosedAfterRegistrationIsNoOp(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaClosedAfterReplicaDownDecrementsUsageCount"_test = [] { Cases().ReplicaClosedAfterReplicaDownDecrementsUsageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/ReplicaClosedReducesCodePackageCount"_test = [] { Cases().ReplicaClosedReducesCodePackageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/MultipleReplicaClosedReducesCodePackageCount"_test = [] { Cases().MultipleReplicaClosedReducesCodePackageCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRSuccessShouldReturnSucceessAndIncrementCalled"_test = [] { Cases().FSRSuccessShouldReturnSucceessAndIncrementCalled(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRSuccessWithFailureToIncrementShouldReturnRAServiceTypeNotRegistered"_test = [] { Cases().FSRSuccessWithFailureToIncrementShouldReturnRAServiceTypeNotRegistered(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRSuccessShouldReturnSuccessAndClearWarningReportIfWarningReportAlreadyGenerated"_test = [] { Cases().FSRSuccessShouldReturnSuccessAndClearWarningReportIfWarningReportAlreadyGenerated(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRWithRetryableErrorShouldIncreaseFailureCount"_test = [] { Cases().FSRWithRetryableErrorShouldIncreaseFailureCount(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRWithNonRetryableErrorShouldReturnActualErrorAndFailureCountNoChange"_test = [] { Cases().FSRWithNonRetryableErrorShouldReturnActualErrorAndFailureCountNoChange(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRWithRetryableErrorShouldIncreaseFailureCountAndReportWarningIfAtWarningThreshold"_test = [] { Cases().FSRWithRetryableErrorShouldIncreaseFailureCountAndReportWarningIfAtWarningThreshold(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRWithRetryableErrorShouldIncreaseFailureCountAndNotReportWarningIfBeyondWarningThreshold"_test = [] { Cases().FSRWithRetryableErrorShouldIncreaseFailureCountAndNotReportWarningIfBeyondWarningThreshold(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/FSRWithRetryableErrorShouldIncreaseFailureCountAndReturnActualErrorIfAtDropThreshold"_test = [] { Cases().FSRWithRetryableErrorShouldIncreaseFailureCountAndReturnActualErrorIfAtDropThreshold(); };
    "Unit/TestServiceTypeRegistrationWrapperSuite/StartCallShouldSetRetryableErrorStateCorrectly"_test = [] { Cases().StartCallShouldSetRetryableErrorStateCorrectly(); };
};
}


}
