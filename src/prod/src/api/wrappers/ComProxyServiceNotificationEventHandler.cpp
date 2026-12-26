// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IServiceNotificationEventHandler.h"
#include "api/wrappers/ComServiceNotification.h"
#include "api/wrappers/ComProxyServiceNotificationEventHandler.h"

import std;

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyServiceNotificationEventHandler  Implementation
//
ComProxyServiceNotificationEventHandler::ComProxyServiceNotificationEventHandler(
    ComPointer<IFabricServiceNotificationEventHandler > const & comImpl)
    : ComponentRoot(),
    IServiceNotificationEventHandler(),
    comImpl_(comImpl)
{
}

ComProxyServiceNotificationEventHandler::~ComProxyServiceNotificationEventHandler()
{
}

ErrorCode ComProxyServiceNotificationEventHandler::OnNotification(IServiceNotificationPtr const & ptr)
{
    auto comPtr = make_com<ComServiceNotification, IFabricServiceNotification>(ptr);
    return ErrorCode::FromHResult(comImpl_->OnNotification(comPtr.GetRawPointer()));
}
