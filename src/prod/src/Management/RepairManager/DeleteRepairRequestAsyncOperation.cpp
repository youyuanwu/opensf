// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RepairReplicaTypes.h"
#include "DeleteRepairRequestAsyncOperation.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Transport;
using namespace Reliability;
using namespace Naming;
using namespace ClientServerTransport;

using namespace Management::RepairManager;

StringLiteral const TraceComponent("DeleteRepairRequestAsyncOperation");

DeleteRepairRequestAsyncOperation::DeleteRepairRequestAsyncOperation(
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
    , body_()
{
}

DeleteRepairRequestAsyncOperation::DeleteRepairRequestAsyncOperation(
    /* [in] */ RepairManagerServiceReplica & owner,
    DeleteRepairTaskMessageBody && requestBody,
    Common::ActivityId const & activityId,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
    : ClientRequestAsyncOperation(
        owner,
        activityId,
        timeout,
        callback,
        root)
    , body_(requestBody)
{
}

AsyncOperationSPtr DeleteRepairRequestAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    if (this->HasRequest && !this->Request.GetBody(body_))
    {
        return this->Replica.RejectInvalidMessage(
            std::move(clientRequest),
            callback,
            root);
    }

    if (!body_.Scope)
    {
        return this->Replica.RejectInvalidMessage(
            std::move(clientRequest),
            callback,
            root);
    }

    return this->Replica.BeginAcceptDeleteRepairRequest(
        *body_.Scope,
        body_.TaskId,
        body_.Version,
        std::move(clientRequest),
        timeout,
        callback,
        root);
}

ErrorCode DeleteRepairRequestAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    // Base class will set the simple success reply
    return this->Replica.EndAcceptDeleteRepairRequest(operation);
}
