// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FailoverUnitTypes.h"
#include "Infrastructure.CommitTypeDescription.h"
#include "Infrastructure.Clock.h"
#include "Test.Utility.TestLog.h"
#include "Test.Utility.Verify.h"
#include "Test.Utility.ConfigurationManager.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"
#include "Test.Utility.Clock.h"
#include "Test.Utility.FMMessageStateHolder.h"

import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestUnit_ReplicaUploadState : public TestBase
{
protected:
    TestUnit_ReplicaUploadState() :
    uploadState_(&holder_.FMMessageStateObj, *FailoverManagerId::Fmm)
    {        
    }

    void MarkUploadPending()
    {
        auto context = CreateContext();
        uploadState_.MarkUploadPending(context);
    }

    void Upload()
    {
        auto context = CreateContext();
        uploadState_.UploadReplica(context);
    }

    void OnUploaded()
    {
        auto context = CreateContext();
        uploadState_.OnUploaded(context);
    }

    void VerifyUploadPendingFlagIs(bool expected)
    {
        Verify::AreEqual(expected, uploadState_.IsUploadPending, L"IsUploadPending");
    }

    void VerifyMessageStageIs(FMMessageStage::Enum expected)
    {
        Verify::AreEqual(expected, holder_.FMMessageStateObj.MessageStage, L"MessageStage");
    }

    void VerifyMessageStageIsNoneAndNoCommit()
    {
        VerifyMessageStageIs(FMMessageStage::None);

        VerifyNoCommit();
    }

    FMMessageStateHolder holder_;
    ReplicaUploadState uploadState_;
};

namespace Unit
{

namespace TestUnit_ReplicaUploadStateSuite
{
struct Cases : TestUnit_ReplicaUploadState
{
    void InitialValues();
    void MarkAsUploadPending_SetsFlag();
    void MarkAsUploadPending_DoesNotChangeFMState();
    void MarkAsUploadPendingWhenUploadAlreadyPendingAsserts();
    void Upload_InformsMessageStageIfNeeded();
    void Upload_NoOpIfRequestNotPending();
    void Upload_DuplicateIsNoOp();
    void Upload_NoOpIfAlreadyAcknowledged();
    void Uploaded_NoOpIfNotPending();
    void Uploaded_TellsFMMessageStageThatUploadIsCompleteIfPending();
    void Uploaded_ClearsFlag();
    void Uploaded_NoOpIfAlreadyAcknowledeged();
};

void Cases::InitialValues()
{
    VerifyUploadPendingFlagIs(false);

    VerifyMessageStageIs(FMMessageStage::None);
}

void Cases::MarkAsUploadPending_SetsFlag()
{
    MarkUploadPending();

    VerifyUploadPendingFlagIs(true);

    VerifyInMemoryCommit();
}

void Cases::MarkAsUploadPending_DoesNotChangeFMState()
{
    MarkUploadPending();

    VerifyMessageStageIs(FMMessageStage::None);
}

void Cases::MarkAsUploadPendingWhenUploadAlreadyPendingAsserts()
{
    MarkUploadPending();

    Verify::Asserts([&]() {MarkUploadPending(); }, L"Upload pending should assert");
}

void Cases::Upload_InformsMessageStageIfNeeded()
{
    MarkUploadPending();

    Upload();

    VerifyMessageStageIs(FMMessageStage::ReplicaUpload);
}

void Cases::Upload_NoOpIfRequestNotPending()
{
    // Should not happen but no way to validate this without additional state
    Upload();

    VerifyMessageStageIsNoneAndNoCommit();
}

void Cases::Upload_DuplicateIsNoOp()
{
    MarkUploadPending();

    Upload();

    Upload();

    VerifyMessageStageIs(FMMessageStage::ReplicaUpload);

    VerifyNoCommit();
}

void Cases::Upload_NoOpIfAlreadyAcknowledged()
{
    MarkUploadPending();

    OnUploaded();

    Upload();

    VerifyMessageStageIsNoneAndNoCommit();
}

void Cases::Uploaded_NoOpIfNotPending()
{
    // Deleted replica gets a message from fm
    OnUploaded();

    VerifyMessageStageIsNoneAndNoCommit();
}

void Cases::Uploaded_TellsFMMessageStageThatUploadIsCompleteIfPending()
{
    MarkUploadPending();

    OnUploaded();

    VerifyMessageStageIs(FMMessageStage::None);
}

void Cases::Uploaded_ClearsFlag()
{
    MarkUploadPending();

    OnUploaded();

    VerifyUploadPendingFlagIs(false);

    VerifyInMemoryCommit();
}

void Cases::Uploaded_NoOpIfAlreadyAcknowledeged()
{
    MarkUploadPending();

    OnUploaded();

    OnUploaded();

    VerifyMessageStageIs(FMMessageStage::None);

    VerifyNoCommit();
}

static const boost::ut::suite<"Unit/TestUnit_ReplicaUploadStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestUnit_ReplicaUploadStateSuite/InitialValues"_test = [] { Cases().InitialValues(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/MarkAsUploadPending_SetsFlag"_test = [] { Cases().MarkAsUploadPending_SetsFlag(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/MarkAsUploadPending_DoesNotChangeFMState"_test = [] { Cases().MarkAsUploadPending_DoesNotChangeFMState(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/MarkAsUploadPendingWhenUploadAlreadyPendingAsserts"_test = [] { Cases().MarkAsUploadPendingWhenUploadAlreadyPendingAsserts(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Upload_InformsMessageStageIfNeeded"_test = [] { Cases().Upload_InformsMessageStageIfNeeded(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Upload_NoOpIfRequestNotPending"_test = [] { Cases().Upload_NoOpIfRequestNotPending(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Upload_DuplicateIsNoOp"_test = [] { Cases().Upload_DuplicateIsNoOp(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Upload_NoOpIfAlreadyAcknowledged"_test = [] { Cases().Upload_NoOpIfAlreadyAcknowledged(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Uploaded_NoOpIfNotPending"_test = [] { Cases().Uploaded_NoOpIfNotPending(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Uploaded_TellsFMMessageStageThatUploadIsCompleteIfPending"_test = [] { Cases().Uploaded_TellsFMMessageStageThatUploadIsCompleteIfPending(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Uploaded_ClearsFlag"_test = [] { Cases().Uploaded_ClearsFlag(); };
    "Unit/TestUnit_ReplicaUploadStateSuite/Uploaded_NoOpIfAlreadyAcknowledeged"_test = [] { Cases().Uploaded_NoOpIfAlreadyAcknowledeged(); };
};
}

}
