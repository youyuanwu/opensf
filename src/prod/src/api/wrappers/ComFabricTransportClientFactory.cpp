// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "api/definitions/InterfacePointers.h"
#include "Communication/TcpServiceCommunication/ServiceCommunicationTransportSettings.h"
#include "api/definitions/IServiceCommunicationClientFactory.h"
#include "Common/BatchJobQueue.h"
#include "Communication/TcpServiceCommunication/ServiceCommunicationClientFactory.h"
#include "api/wrappers/ComFabricTransportClient.h"
#include "api/wrappers/ComFabricTransportClientFactory.h"

import std;
import opensf.api.communication;

using namespace Common;
using namespace Api;
using namespace Communication::TcpServiceCommunication;

ComFabricTransportClientFactory::ComFabricTransportClientFactory( /* [in] */ IFabricTransportMessageDisposer *disposeProcessor)
{
    auto root = std::make_shared<ComponentRoot>();
    this->comDisposerImpl_.SetAndAddRef(disposeProcessor);
    this->impl_ = Communication::TcpServiceCommunication::ServiceCommunicationClientFactory::Create();
    this->disposeQueue_ = std::make_unique<BatchJobQueue<ComFabricTransportMessageCPtr,
        ComponentRoot>>(
            L"DisposeQueue",
            [this](std::vector<ComFabricTransportMessageCPtr> & items, ComponentRoot &)
    {
        DisposeMessages(comDisposerImpl_, items);
    },
        *root,
        false,
        0);
}

ComFabricTransportClientFactory::~ComFabricTransportClientFactory()
{
}

ComFabricTransportClientFactory& ComFabricTransportClientFactory::GetComFabricTransportClientFactory(/* [in] */ IFabricTransportMessageDisposer *disposeProcessor)
{
    static auto factory = make_global<ComFabricTransportClientFactory>(disposeProcessor);
    return *factory;
}


/* [entry] */ HRESULT ComFabricTransportClientFactory::CreateFabricTransportClient(
    /* [in] */ REFIID riid,
    /* [in] */ LPCWSTR connectionAddress,
    /* [in] */ const FABRIC_TRANSPORT_SETTINGS *settings,
    /* [in] */ IFabricTransportCallbackMessageHandler *notificationHandler,
    /* [in] */ IFabricTransportClientEventHandler *connectionEventHandler,
    /* [out, retval][nullable_result] */ IFabricTransportClient ** client)
{

    if (riid != IID_IFabricTransportClient)
    {
        return ComUtility::OnPublicApiReturn(E_NOINTERFACE);
    }

    if (client == NULL)
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    std::wstring address;
    auto hr = StringUtility::LpcwstrToWstring(connectionAddress, false, address);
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


    IServiceCommunicationClientPtr clientPtr;

    error = impl_->CreateServiceCommunicationClient(
        address,
        transportsettings,
        CreateMessageHandler(notificationHandler),
        CreateConnectionEvents(connectionEventHandler),
        clientPtr,
        true);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    ComPointer<IFabricTransportClient> clientCPtr = make_com<ComFabricTransportClient, IFabricTransportClient>(clientPtr, [this](ComPointer<IFabricTransportMessage> message) {

        if (!this->disposeQueue_->Enqueue(std::move(message)))
        {//if Enqueue Fails(e.g Queue Full), then Dispose will be called on the same threads
            message->Dispose();
        }
    });
    *client = clientCPtr.DetachNoRelease();
    return S_OK;
}
