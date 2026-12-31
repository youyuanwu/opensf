// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "ProvisionApplicationTypeAsyncOperation.h"

using namespace Common;

using namespace Management::ClusterManager;

AsyncOperationSPtr ProvisionApplicationTypeAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout, 
    AsyncCallback const & callback, 
    AsyncOperationSPtr const & root)
{
    ProvisionApplicationTypeDescription body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.BeginAcceptProvisionApplicationType(
            body,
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

ErrorCode ProvisionApplicationTypeAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    return this->Replica.EndAcceptProvisionApplicationType(operation);
}
