// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

TestCommandListQueryResult::TestCommandListQueryResult()
    : operationId_()
    , testCommandState_()
    , testCommandType_()
{
}

TestCommandListQueryResult::TestCommandListQueryResult(
    Common::Guid const & operationId,     
    FABRIC_TEST_COMMAND_PROGRESS_STATE state,
    FABRIC_TEST_COMMAND_TYPE type)
    : operationId_(operationId)
    , testCommandState_(state)
    , testCommandType_(type)
{
}

TestCommandListQueryResult::TestCommandListQueryResult(TestCommandListQueryResult &&other)
    : operationId_(std::move(other.operationId_))
    , testCommandState_(std::move(other.testCommandState_))
    , testCommandType_(std::move(other.testCommandType_))
{
}

TestCommandListQueryResult & TestCommandListQueryResult::operator = (TestCommandListQueryResult && other)
{
    if (this != &other)
    {
        operationId_ = std::move(other.operationId_);
        testCommandState_ = std::move(other.testCommandState_);
        testCommandType_ = std::move(other.testCommandType_);
    }

    return *this;
}

void TestCommandListQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap &,
    /* [out] */ TEST_COMMAND_QUERY_RESULT_ITEM & publicResult) const
{
    publicResult.OperationId = operationId_.AsGUID();
    publicResult.TestCommandState = testCommandState_;
    publicResult.TestCommandType = testCommandType_;
}

void TestCommandListQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring TestCommandListQueryResult::ToString() const
{   
    return wformatString("OperationId = '{0}', State = '{1}', ActionType = '{2}'",
        operationId_,
        static_cast<Common::Win32ULong>(testCommandState_),
        static_cast<Common::Win32ULong>(testCommandType_));
}


