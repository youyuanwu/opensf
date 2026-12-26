// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComFabricTransportDummyCallbackHandler.h"
#include "Common/TimeSpan.h"

using namespace Common;
using namespace std;
using  namespace Communication::TcpServiceCommunication;

ComFabricTransportDummyCallbackHandler::ComFabricTransportDummyCallbackHandler()
{
}

HRESULT  ComFabricTransportDummyCallbackHandler::HandleOneWay(
    IFabricTransportMessage *message)
{
	UNREFERENCED_PARAMETER(message);
    
    this->recievedEvent.Set();
    return S_OK;
}

bool ComFabricTransportDummyCallbackHandler::IsMessageRecieved(TimeSpan timespan)
{
    return this->recievedEvent.WaitOne(timespan);
}
