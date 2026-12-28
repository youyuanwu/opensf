// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComImports.h"
#include "ComFabricTransportDummyHandler.h"

import std;
import opensf.common.strings;

using namespace Common;
using namespace std;
using  namespace Communication::TcpServiceCommunication;

ComFabricTransportDummyHandler::ComFabricTransportDummyHandler(ComPointer<IFabricTransportMessage>  reply)
{
    this->reply_ = reply;
}

HRESULT ComFabricTransportDummyHandler::BeginProcessRequest(
    LPCWSTR clientId,
    IFabricTransportMessage *message,
    DWORD timeoutMilliseconds,
    IFabricAsyncOperationCallback * callback,
    IFabricAsyncOperationContext ** context)
{
	static_cast<void>(message);
	static_cast<void>(timeoutMilliseconds);

    ComPointer<ComCompletedAsyncOperationContext> operation = make_com<ComCompletedAsyncOperationContext>();
    HRESULT hr = operation->Initialize(ComponentRootSPtr(), callback);

    if (FAILED(hr))
    {
        return hr;
    }

    wstring sclientId;
    hr = StringUtility::LpcwstrToWstring(clientId,
                                         false,
                                         ParameterValidator::MinStringSize,
                                         ParameterValidator::MaxStringSize,
                                         sclientId);
    if (FAILED(hr))
    {
        return hr;
    }

    ComAsyncOperationContextCPtr baseOperation;
    baseOperation.SetNoAddRef(operation.DetachNoRelease());
    hr = baseOperation->Start(baseOperation);
    if (FAILED(hr))
    {
        return hr;
    }

    *context = baseOperation.DetachNoRelease();
    return S_OK;
}

HRESULT ComFabricTransportDummyHandler::EndProcessRequest(
    IFabricAsyncOperationContext * context,
    IFabricTransportMessage ** reply)
{
    reply_->QueryInterface(IID_IFabricTransportMessage, reinterpret_cast<void**>(reply));
    return ComCompletedAsyncOperationContext::End(context);
}

HRESULT  ComFabricTransportDummyHandler::HandleOneWay(
    LPCWSTR clientId,
    IFabricTransportMessage *message)
{
	static_cast<void>(message);

    wstring sclientId;
    auto hr = StringUtility::LpcwstrToWstring(
        clientId,
        false,
        ParameterValidator::MinStringSize,
        ParameterValidator::MaxStringSize,
        sclientId);

    if (FAILED(hr))
    {
        return hr;
    }

    return S_OK;
}
