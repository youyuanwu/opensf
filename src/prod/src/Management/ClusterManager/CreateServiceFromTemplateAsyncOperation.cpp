// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestMacros.h"

import std;
import opensf.clustermanager.requests;

#include "CreateServiceFromTemplateAsyncOperation.h"

using namespace Common;
using namespace std;

using namespace Management::ClusterManager;


AsyncOperationSPtr CreateServiceFromTemplateAsyncOperation::BeginAcceptRequest(
    ClientRequestSPtr && clientRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & root)
{
    CreateServiceFromTemplateMessageBody body;
    if (this->Request.GetBody(body))
    {
        return this->Replica.BeginAcceptCreateServiceFromTemplate(
            body.ApplicationName,
            body.ServiceName,
            body.ServiceDnsName,
            ServiceModelTypeName(body.ServiceType),
            body.PackageActivationMode,
            std::move(const_cast<Common::ByteBuffer &>(body.InitializationData)),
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

ErrorCode CreateServiceFromTemplateAsyncOperation::EndAcceptRequest(AsyncOperationSPtr const & operation)
{
    return this->Replica.EndAcceptCreateServiceFromTemplate(operation);
}
