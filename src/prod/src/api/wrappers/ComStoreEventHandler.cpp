// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/AsyncOperationFwd.h"
#include "api/definitions/IStoreEventHandler.h"
#include "api/wrappers/ComStoreEventHandler.h"

import std;

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComStoreEventHandler::ComStoreEventHandler Implementation
//

ComStoreEventHandler::ComStoreEventHandler(IStoreEventHandlerPtr const & impl)
    : IFabricStoreEventHandler(),
    ComUnknownBase(),
    impl_(impl)
{
}

ComStoreEventHandler::~ComStoreEventHandler()
{
}

void ComStoreEventHandler::OnDataLoss(void)
{
    impl_->OnDataLoss();
}
