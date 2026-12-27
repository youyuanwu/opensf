// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricServiceCommunication_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/StringUtility.h"
#include "Communication/TcpServiceCommunication/ServiceCommunicationTransportSettings.h"
#include "Common/Socket.h"
#include "Common/ParameterValidator.h"
#include "api/definitions/IServiceCommunicationListenerFactory.h"
#include "api/wrappers/ComFabricServiceCommunicationListener.h"
#include "api/wrappers/ComFabricServiceCommunicationListenerFactory.h"

import std;
import opensf.api.communication;
import opensf.transport.endpoints;

using namespace std;
using namespace Common;
using namespace Transport;
using namespace Api;
using namespace Communication::TcpServiceCommunication;

ComFabricServiceCommunicationListenerFactory::ComFabricServiceCommunicationListenerFactory(IServiceCommunicationListenerFactory  & impl)
    : impl_(impl)
{
    //Socket Startup to be called  before  parsing any endpoint string
    Common::Sockets::Startup();
}

ComFabricServiceCommunicationListenerFactory::~ComFabricServiceCommunicationListenerFactory()
{
}


/* [entry] */ HRESULT ComFabricServiceCommunicationListenerFactory::CreateFabricServiceCommunicationListener(
    /* [in] */ __RPC__in REFIID riid,
    /* [in] */ __RPC__in const FABRIC_SERVICE_TRANSPORT_SETTINGS *settings,
    /* [in] */ __RPC__in const FABRIC_SERVICE_LISTENER_ADDRESS * address,
    /* [in] */ __RPC__in  IFabricCommunicationMessageHandler *clientRequestHandler,
    /* [in] */ __RPC__in  IFabricServiceConnectionHandler *clientConnectionHandler,
    /* [out, retval] */ __RPC__deref_out_opt IFabricServiceCommunicationListener ** listener)
{
    if (riid != IID_IFabricServiceCommunicationListener) { return ComUtility::OnPublicApiReturn(E_NOINTERFACE); }
    if (listener == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    wstring ipAddressOrFQDN;
    auto  hr = StringUtility::LpcwstrToWstring(address->IPAddressOrFQDN,
        false,
        ParameterValidator::MinStringSize,
        ParameterValidator::MaxStringSize,
        ipAddressOrFQDN);

    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    wstring servicePath;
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

    error = impl_.CreateServiceCommunicationListener(move(transportsettings),
        listenAddress,
        servicePath,
        CreateMessageHandler(clientRequestHandler),
        CreateConnectionHandler(clientConnectionHandler),
        listenerPtr);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    ComPointer<IFabricServiceCommunicationListener> listenerCPtr = make_com<ComFabricServiceCommunicationListener, IFabricServiceCommunicationListener>(listenerPtr);
    *listener = listenerCPtr.DetachNoRelease();
    return S_OK;
}


wstring ComFabricServiceCommunicationListenerFactory::GetListenerAddress(
    wstring const & ipAddressOrFQDN,
    ULONG port)
{
    return TcpTransportUtility::ConstructAddressString(ipAddressOrFQDN, port);
}
