// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "dummyservice.h"
#include "Transport/Message.h"

import std;

using namespace std;
using namespace Common;
using namespace Transport;
using  namespace Communication::TcpServiceCommunication;

Common::AsyncOperationSPtr DummyService::BeginProcessRequest(
    wstring const & clientId,
    MessageUPtr && message, 
	TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
	static_cast<void>(clientId);
	static_cast<void>(message);
	static_cast<void>(timeout);

    return AsyncOperation::CreateAndStart<Common::CompletedAsyncOperation>(Common::ErrorCodeValue::Success, callback, parent);
}

Common::ErrorCode DummyService::EndProcessRequest(
    AsyncOperationSPtr const &  operation,
    MessageUPtr & reply)
{
    reply = make_unique<Message>();
    Common::AsyncOperation::End<CompletedAsyncOperation>(operation);
    return ErrorCodeValue::Success;
}

Common::ErrorCode DummyService::HandleOneWay(
    std::wstring const & clientId,
    Transport::MessageUPtr && message)
{
	static_cast<void>(clientId);
	static_cast<void>(message);

    notificationHandled_.Set();
    return ErrorCodeValue::Success;
}
