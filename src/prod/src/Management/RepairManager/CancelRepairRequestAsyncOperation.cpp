// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairReplicaTypes.h"
#include "CancelRepairRequestAsyncOperation.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Transport;
using namespace Reliability;
using namespace Naming;
using namespace ClientServerTransport;

using namespace Management::RepairManager;

StringLiteral const TraceComponent("CancelRepairRequestAsyncOperation");

CancelRepairRequestAsyncOperation::CancelRepairRequestAsyncOperation(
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

AsyncOperationSPtr CancelRepairRequestAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    CancelRepairTaskMessageBody body;
    if (this->Request.GetBody(body))
    {
        if (!body.Scope)
        {
            return this->Replica.RejectInvalidMessage(
                std::move(clientRequest),
                callback,
                root);
        }

        return this->Replica.BeginAcceptCancelRepairRequest(
            *body.Scope,
            body.TaskId,
            body.Version,
            body.RequestAbort,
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

ErrorCode CancelRepairRequestAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    std::int64_t commitVersion = 0;
    ErrorCode error = this->Replica.EndAcceptCancelRepairRequest(operation, commitVersion);

    if (error.IsSuccess())
    {
        auto body = std::make_unique<UpdateRepairTaskReplyMessageBody>(commitVersion);
        this->SetReply(std::move(RepairManagerTcpMessage::GetClientOperationSuccess(std::move(body))->GetTcpMessage()));
    }

    return error;
}
