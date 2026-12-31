//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "CreateVolumeAsyncOperation.h"

using namespace Common;
using namespace ClientServerTransport;
using namespace Management::ClusterManager;

AsyncOperationSPtr CreateVolumeAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout, 
    AsyncCallback const & callback, 
    AsyncOperationSPtr const & root)
{
    CreateVolumeMessageBody body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.VolMgr->BeginCreateVolume(
            body.VolumeDescription,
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

ErrorCode CreateVolumeAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    return this->Replica.VolMgr->EndCreateVolume(operation);
}


