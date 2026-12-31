//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/ComponentRoot.h"
#include "api/definitions/InterfacePointers.h"
#include "ClientPointers.h"
#include "api/definitions/ISystemServiceApiResult.h"
#include "CallSystemServiceResult.h"

import std;
import opensf.common.tracing;

using namespace Client;

CallSystemServiceResult::CallSystemServiceResult(
    std::wstring && result)
    : result_(std::move(result))
{
}

std::wstring const & CallSystemServiceResult::GetResult()
{
    return result_;
}
