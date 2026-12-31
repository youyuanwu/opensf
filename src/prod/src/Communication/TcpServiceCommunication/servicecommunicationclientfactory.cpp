// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "ServiceCommunicationClientFactory.h"
#include "ServiceCommunicationClient.h"

import std;

using namespace Api;
using namespace Common;
using namespace Communication::TcpServiceCommunication;

IServiceCommunicationClientFactoryPtr ServiceCommunicationClientFactory::Create()
{
    std::shared_ptr<ServiceCommunicationClientFactory> factorySPtr(new ServiceCommunicationClientFactory());
    return RootedObjectPointer<IServiceCommunicationClientFactory>(factorySPtr.get(), factorySPtr->CreateComponentRoot());
}

ErrorCode ServiceCommunicationClientFactory::CreateServiceCommunicationClient(
    std::wstring const & address,
    ServiceCommunicationTransportSettingsUPtr const & setting,
    IServiceCommunicationMessageHandlerPtr const & notificationHandler,
    IServiceConnectionEventHandlerPtr const & connectionEventHandler,
    /* [out] */ IServiceCommunicationClientPtr & result,
    bool explicitConnect)
{
    auto clientSptr = std::make_shared<ServiceCommunicationClient>(setting,
                                                              address,
                                                              notificationHandler,
                                                              connectionEventHandler,
                                                              explicitConnect);
    auto error = clientSptr->Open();
    if (error.IsSuccess())
    {
        result = RootedObjectPointer<IServiceCommunicationClient>(clientSptr.get(), clientSptr->CreateComponentRoot());
    }
    return error;
}
