//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "CreateSingleInstanceApplicationAsyncOperation.h"

using namespace ClientServerTransport;
using namespace Common;
using namespace Management::ClusterManager;
using namespace ServiceModel;

StringLiteral const TraceComponent("CreateSingleInstanceApplicationAsyncOperation");

AsyncOperationSPtr CreateSingleInstanceApplicationAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    CreateApplicationResourceMessageBody body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.BeginAcceptCreateSingleInstanceApplication(
            body.TakeDescription(),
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

ErrorCode CreateSingleInstanceApplicationAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    return this->Replica.EndAcceptCreateSingleInstanceApplication(operation);
}
