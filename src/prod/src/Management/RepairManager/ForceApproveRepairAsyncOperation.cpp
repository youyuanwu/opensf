// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairReplicaTypes.h"
#include "ForceApproveRepairAsyncOperation.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Transport;
using namespace Reliability;
using namespace Naming;
using namespace ClientServerTransport;

using namespace Management::RepairManager;

StringLiteral const TraceComponent("ForceApproveRepairAsyncOperation");

ForceApproveRepairAsyncOperation::ForceApproveRepairAsyncOperation(
    /* [in] */ RepairManagerServiceReplica & owner,
    MessageUPtr && request,
    IpcReceiverContextUPtr && receiverContext,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
    : ClientRequestAsyncOperation(
        owner,
        std::move(request),
        std::move(receiverContext),
        timeout,
        callback,
        root)
{
}

AsyncOperationSPtr ForceApproveRepairAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    ApproveRepairTaskMessageBody body;
    if (this->Request.GetBody(body))
    {
        if (!body.Scope)
        {
            return this->Replica.RejectInvalidMessage(
                std::move(clientRequest),
                callback,
                root);
        }

        return this->Replica.BeginAcceptForceApproveRepair(
            *body.Scope,
            body.TaskId,
            body.Version,
            std::move(clientRequest),
            timeout,
            callback,
            root);
    }
    else
    {
        return this->Replica.RejectInvalidMessage(
            std::move(clientRequest),
            callback,
            root);
    }
}

ErrorCode ForceApproveRepairAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    std::int64_t commitVersion = 0;
    ErrorCode error = this->Replica.EndAcceptForceApproveRepair(operation, commitVersion);

    if (error.IsSuccess())
    {
        auto body = std::make_unique<UpdateRepairTaskReplyMessageBody>(commitVersion);
        this->SetReply(RepairManagerTcpMessage::GetClientOperationSuccess(std::move(body))->GetTcpMessage());
    }

    return error;
}
