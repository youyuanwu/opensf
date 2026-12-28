// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.hosting.com;

using namespace std;
using namespace Common;
using namespace Hosting2;

// ********************************************************************************************************************
// ComFabricNodeContextResult::ComFabricNodeContextResult Implementation
//

ComFabricNodeContextResult::ComFabricNodeContextResult(
    FabricNodeContextResultImplSPtr impl)
    : IFabricNodeContextResult2(),
    ComUnknownBase(),
    nodeContextImplSPtr_(impl)
{
}

ComFabricNodeContextResult::~ComFabricNodeContextResult()
{
}

const FABRIC_NODE_CONTEXT * ComFabricNodeContextResult::get_NodeContext( void)
{
    return nodeContextImplSPtr_->get_NodeContext();
}

Win32Long ComFabricNodeContextResult::GetDirectory(
    /* [in] */ wchar_t const * logicalDirectoryName,
    /* [out, retval] */ IFabricStringResult **directoryPath)
{
    wstring logicalDirectoryNameStr;
    auto hr = StringUtility::LpcwstrToWstring(logicalDirectoryName, false /* acceptsNull */, logicalDirectoryNameStr);
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    wstring result;
    auto error = nodeContextImplSPtr_->GetDirectory(logicalDirectoryNameStr, result);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(result, directoryPath));
}
