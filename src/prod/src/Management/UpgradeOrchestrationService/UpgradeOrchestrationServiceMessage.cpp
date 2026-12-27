// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "client/ClientServerTransport/ServiceMessageTypes.h"
#include "UpgradeOrchestrationServiceMessage.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace SystemServices;
using namespace Management::UpgradeOrchestrationService;

GlobalWString UpgradeOrchestrationServiceMessage::OperationSuccessAction = make_global<wstring>(L"OperationSuccessAction");

void UpgradeOrchestrationServiceMessage::SetHeaders(Message & message, wstring const & action)
{
    message.Headers.Add(ActionHeader(action));
    message.Headers.Add(ActorHeader(Actor::UOS));
    message.Headers.Add(FabricActivityHeader(Guid::NewGuid()));
}
