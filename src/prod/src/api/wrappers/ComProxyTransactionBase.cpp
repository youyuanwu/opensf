// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "Common/AsyncOperationFwd.h"
#include "api/definitions/ITransactionBase.h"

module opensf.api.transactions;

import std;
import opensf.api.proxies;

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyTransactionBase Implementation
//
ComProxyTransactionBase::ComProxyTransactionBase(
    ComPointer<IFabricTransactionBase> const & comImpl)
    : ComponentRoot(),
    ITransactionBase(),
    comImpl_(comImpl)
{
}

ComProxyTransactionBase::~ComProxyTransactionBase()
{
}

Guid ComProxyTransactionBase::get_Id()
{
    return Guid(*(comImpl_->get_Id()));
}

FABRIC_TRANSACTION_ISOLATION_LEVEL ComProxyTransactionBase::get_IsolationLevel()
{
    return comImpl_->get_IsolationLevel();
}

ITransactionBasePtr Api::GetTransactionBase(IFabricTransactionBase * transaction)
{
    return UnwrapOrCreateProxy<ITransactionBase, ComTransactionBase, ComProxyTransactionBase>(
        transaction, CLSID_ComTransactionBase);
}
