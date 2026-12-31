// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "ServiceCommunicationListenerFactory.h"
#include "ServiceCommunicationListener.h"
#include "ServiceCommunicationTransport.h"
#include "ServiceCommunicationTransportSettings.h"

import std;
import opensf.common.tracing;

using namespace Api;
using namespace Common;
using namespace Communication::TcpServiceCommunication;

static const StringLiteral FactoryTraceType("ServiceCommunicationListenerFactory");

ServiceCommunicationListenerFactory::ServiceCommunicationListenerFactory()
{
}

IServiceCommunicationListenerFactory& ServiceCommunicationListenerFactory::GetServiceCommunicationListenerFactory()
{
    static auto factory = make_global<ServiceCommunicationListenerFactory>();
    return *factory;
}

ErrorCode ServiceCommunicationListenerFactory::CreateServiceCommunicationListener(
    ServiceCommunicationTransportSettingsUPtr && settings,
    std::wstring const& address,
    std::wstring const& path,
    IServiceCommunicationMessageHandlerPtr const & clientRequestHandler,
    IServiceConnectionHandlerPtr const & clientConnectionHandler,
    /* [out] */ IServiceCommunicationListenerPtr & listener)
{
    IServiceCommunicationTransportSPtr transportSPtr = nullptr;
    ErrorCode error;
    {
        WriteInfo(FactoryTraceType, "Creating Listener for Address: {0} ,path: {1} ", address, path);

        AcquireWriteLock writeLock(knownTransportsMapLock_);
        if (knownTransports_.count(address) == 0)
        {
            error = CreateServiceCommunicationTransportCallerHoldsLock(std::move(settings), address, transportSPtr);
            if (!error.IsSuccess())
            {
                WriteWarning(
                    FactoryTraceType,
                    "{0} Failed to Create Service Transport :",
                    error);
                return error;
            }
        }
        else
        {

            auto transportWPtr = knownTransports_[address];
            transportSPtr = transportWPtr.lock();
            if (!transportSPtr || transportSPtr->IsClosed())
            {
                error = CreateServiceCommunicationTransportCallerHoldsLock(std::move(settings), address, transportSPtr);

                if (!error.IsSuccess())
                {
                    WriteWarning(
                        FactoryTraceType,
                        "{0} Failed to Create Service Transport :",
                        error);
                    return error;
                }
            }
           else
            {
                if (!(transportSPtr->GetSettings() == *settings))
                {
                    WriteWarning(
                        FactoryTraceType,
                        "{0} InCompatible  Transport Settings:",
                        ErrorCodeValue::AddressAlreadyInUse);
                    return ErrorCodeValue::AddressAlreadyInUse;
                }
                else
                {
                    WriteInfo(FactoryTraceType, "Using Existing Transport for this Listener {0}", path);
                }
           }
        }
    }

    error = CreateServiceCommunicationListenerInternal(
        path,
        clientRequestHandler,
        clientConnectionHandler,
        transportSPtr,
        listener);

    return error;
}

ErrorCode ServiceCommunicationListenerFactory::CreateServiceCommunicationTransportCallerHoldsLock(
    ServiceCommunicationTransportSettingsUPtr && settings,
    std::wstring const& address,
    /* [out] */ IServiceCommunicationTransportSPtr &transportSPtr)
{
    ErrorCode error = ServiceCommunicationTransport::Create(std::move(settings),
                                                            address,
                                                            transportSPtr);
    if (!error.IsSuccess())
    {
        WriteWarning(
            FactoryTraceType,
            "{0} Failed to Create Service Transport :",
            error);       
        return error;
    }
    IServiceCommunicationTransportWPtr transportWPtr = transportSPtr;
    knownTransports_[address] = transportWPtr;

    return error;
}

ErrorCode ServiceCommunicationListenerFactory::CreateServiceCommunicationListenerInternal(
    std::wstring const& path,
    IServiceCommunicationMessageHandlerPtr const& clientRequestHandler,
    IServiceConnectionHandlerPtr const& clientConnectionHandler,
    IServiceCommunicationTransportSPtr const& transport,
    /* [out] */ IServiceCommunicationListenerPtr & listener)
{
    ServiceCommunicationListenerSPtr listenerSPtr = std::make_shared<ServiceCommunicationListener>(transport);
                                                                                             
    listenerSPtr->CreateAndSetDispatcher(clientRequestHandler,
                                         clientConnectionHandler,
                                         path);

    listener = RootedObjectPointer<IServiceCommunicationListener>(listenerSPtr.get(), listenerSPtr->CreateComponentRoot());
     return ErrorCodeValue::Success;
}
