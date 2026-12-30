// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include <winerror.h>
#include "Common/ComPointer.h"
import opensf.fabrictypes.internal;
import opensf.fabricimagestore.internal;
#include "Common/ComponentRoot.h"
#include "Common/ErrorCode.h"
#include "Common/TimeSpan.h"
#include "ServiceModel/ProgressUnitType.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/INativeImageStoreProgressEventHandler.h"
#include "api/wrappers/ComProxyNativeImageStoreProgressEventHandler.h"

import std;

using namespace std;
using namespace Common;
using namespace Api;

INativeImageStoreProgressEventHandlerPtr ComProxyNativeImageStoreProgressEventHandler::Create(
    IFabricNativeImageStoreProgressEventHandler const * handler)
{
    if (handler == nullptr)
    {
        return INativeImageStoreProgressEventHandlerPtr();
    }

    ComPointer<IFabricNativeImageStoreProgressEventHandler> comHandler;
    comHandler.SetAndAddRef(const_cast<IFabricNativeImageStoreProgressEventHandler *>(handler));
    auto proxy = make_shared<ComProxyNativeImageStoreProgressEventHandler>(comHandler);
    return INativeImageStoreProgressEventHandlerPtr(proxy.get(), proxy->CreateComponentRoot());
}

// ********************************************************************************************************************
// ComProxyNativeImageStoreProgressEventHandler Implementation
//
ComProxyNativeImageStoreProgressEventHandler::ComProxyNativeImageStoreProgressEventHandler(
    ComPointer<IFabricNativeImageStoreProgressEventHandler> const & comImpl)
    : ComponentRoot()
    , INativeImageStoreProgressEventHandler()
    , comImpl_(comImpl)
{
}

ComProxyNativeImageStoreProgressEventHandler::~ComProxyNativeImageStoreProgressEventHandler()
{
}

ErrorCode ComProxyNativeImageStoreProgressEventHandler::GetUpdateInterval(__out TimeSpan & result)
{
    DWORD milliseconds = 0;
    auto hr = comImpl_->GetUpdateInterval(&milliseconds);

    if (SUCCEEDED(hr)) 
    {
        result = TimeSpan::FromMilliseconds(milliseconds);
    }

    return ErrorCode::FromHResult(hr);
}

ErrorCode ComProxyNativeImageStoreProgressEventHandler::OnUpdateProgress(size_t completedItems, size_t totalItems, ServiceModel::ProgressUnitType::Enum itemType)
{
    return ErrorCode::FromHResult(comImpl_->OnUpdateProgress(completedItems, totalItems, ServiceModel::ProgressUnitType::ToPublicApi(itemType)));
}
