// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "MoveNextUpgradeDomainAsyncOperation.h"

using namespace Common;
using namespace std;

using namespace Management::ClusterManager;


AsyncOperationSPtr MoveNextUpgradeDomainAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    MoveNextUpgradeDomainMessageBody body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.BeginAcceptMoveNextUpgradeDomain(
            body.ApplicationName,
            body.NextUpgradeDomain,
            move(clientRequest),
            timeout,
            callback,
            root);
    }
    else
    {
        return this->Replica.RejectInvalidMessage(
            move(clientRequest),
            callback,
            root);
    }
}

ErrorCode MoveNextUpgradeDomainAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    ErrorCode error = this->Replica.EndAcceptMoveNextUpgradeDomain(operation);

    // Upgrade context may be enqueued
    if (error.IsError(ErrorCodeValue::CMRequestAlreadyProcessing))
    {
        error = ErrorCodeValue::Success;
    }

    if (error.IsSuccess())
    {
        this->TryComplete(operation->Parent, error);
    }

    return error;
}
