// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "DeleteServiceAsyncOperation.h"

using namespace Common;
using namespace std;

using namespace Management::ClusterManager;


AsyncOperationSPtr DeleteServiceAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    DeleteServiceMessageBody body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.BeginAcceptDeleteService(
            body.ApplicationName,
            body.ServiceName,
            body.IsForce,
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

ErrorCode DeleteServiceAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    return this->Replica.EndAcceptDeleteService(operation);
}
