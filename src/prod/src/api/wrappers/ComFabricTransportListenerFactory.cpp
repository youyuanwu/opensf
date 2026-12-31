// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "api/definitions/InterfacePointers.h"
#include "Communication/TcpServiceCommunication/ServiceCommunicationTransportSettings.h"
#include "api/definitions/IServiceCommunicationListenerFactory.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "api/wrappers/ComProxyFabricTransportMessageHandler.h"
#include "api/wrappers/ComFabricTransportListener.h"
#include "api/wrappers/ComFabricTransportListenerFactory.h"

import std;
import opensf.api.communication;
import opensf.transport.endpoints;

using namespace Common;
using namespace Transport;
using namespace Api;
using namespace Communication::TcpServiceCommunication;

ComFabricTransportListenerFactory::ComFabricTransportListenerFactory(IServiceCommunicationListenerFactory  & impl)
: impl_(impl)
{
    //Socket Startup to be called  before  parsing any endpoint string
    Common::Sockets::Startup();
}

ComFabricTransportListenerFactory::~ComFabricTransportListenerFactory()
{
}


/* [entry] */ HRESULT ComFabricTransportListenerFactory::CreateFabricTransportListener(
    /* [in] */ REFIID riid,
    /* [in] */ const FABRIC_TRANSPORT_SETTINGS *settings,
    /* [in] */ const FABRIC_TRANSPORT_LISTEN_ADDRESS * address,
    /* [in] */ IFabricTransportMessageHandler *clientRequestHandler,
    /* [in] */ IFabricTransportConnectionHandler *clientConnectionHandler,
    /* [in] */ IFabricTransportMessageDisposer *disposeProcessor,
    /* [out, retval][nullable_result] */ IFabricTransportListener ** listener)
{
    if (riid != IID_IFabricTransportListener) { return ComUtility::OnPublicApiReturn(E_NOINTERFACE); }
    if (listener == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    std::wstring ipAddressOrFQDN;
    auto  hr = StringUtility::LpcwstrToWstring(address->IPAddressOrFQDN,
                                               false,
                                               ParameterValidator::MinStringSize,
                                               ParameterValidator::MaxStringSize,
                                               ipAddressOrFQDN);

    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    std::wstring servicePath;
    hr = StringUtility::LpcwstrToWstring(address->Path,
                                         false,
                                         ParameterValidator::MinStringSize,
                                         ParameterValidator::MaxStringSize,
                                         servicePath);
    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    ServiceCommunicationTransportSettingsUPtr transportsettings;
    auto error = ServiceCommunicationTransportSettings::FromPublicApi(*settings, transportsettings);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    IServiceCommunicationListenerPtr listenerPtr;
    auto listenAddress = GetListenerAddress(ipAddressOrFQDN, address->Port);
    Common::ComPointer<IFabricTransportMessageDisposer> comdisposerImplPtr;
    comdisposerImplPtr.SetAndAddRef(disposeProcessor);
    Common::ComPointer<IFabricTransportMessageHandler> comImplCPtr;
    comImplCPtr.SetAndAddRef(clientRequestHandler);
    auto proxy = std::make_shared<ComProxyFabricTransportMessageHandler>(comImplCPtr, comdisposerImplPtr);
    
    auto rootedProxy = Common::RootedObjectPointer<IServiceCommunicationMessageHandler>((IServiceCommunicationMessageHandler*)proxy.get(), proxy->CreateComponentRoot());

    error = impl_.CreateServiceCommunicationListener(std::move(transportsettings),
                                                     listenAddress,
                                                     servicePath,
                                                     rootedProxy,
                                                     CreateConnectionHandler(clientConnectionHandler),
                                                     listenerPtr);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    //Not using Wrapperfactory as there is already function for v1 stack using same parameter
    ComPointer<ComFabricTransportListener> listenerCPtr = make_com<ComFabricTransportListener>(listenerPtr);
    *listener = listenerCPtr.DetachNoRelease();
    return S_OK;
}


std::wstring ComFabricTransportListenerFactory::GetListenerAddress(std::wstring const & ipAddressOrFQDN,
                                                                         ULONG port)
{
    return TcpTransportUtility::ConstructAddressString(ipAddressOrFQDN, port);
}
