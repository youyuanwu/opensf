//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/ComponentRoot.h"
#include "api/definitions/InterfacePointers.h"
#include "ClientPointers.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "api/definitions/ISystemServiceApiResult.h"
#include "CallSystemServiceResult.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Client;

CallSystemServiceResult::CallSystemServiceResult(
    wstring && result)
    : result_(move(result))
{
}

wstring const & CallSystemServiceResult::GetResult()
{
    return result_;
}
