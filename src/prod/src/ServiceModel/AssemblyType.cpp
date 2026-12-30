// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.manifest;

using namespace Common;
using namespace ServiceModel;

void DllHostHostedDllKind::WriteToTextWriter(TextWriter & w, Enum const & val)
{
    WriteEnum(w, val);
}

ErrorCode DllHostHostedDllKind::FromPublicApi(FABRIC_DLLHOST_HOSTED_DLL_KIND const & publicVal, /* [out] */ Enum & val)
{
    switch (publicVal)
    {
    case FABRIC_DLLHOST_HOSTED_DLL_KIND_UNMANAGED:
        val = DllHostHostedDllKind::Unmanaged;
        break;
    case FABRIC_DLLHOST_HOSTED_DLL_KIND_MANAGED:
        val = DllHostHostedDllKind::Managed;
        break;
    default:
        return ErrorCode::FromHResult(Common::HResultValues::InvalidArgument);
    }

    return ErrorCode(ErrorCodeValue::Success);
}

FABRIC_DLLHOST_HOSTED_DLL_KIND DllHostHostedDllKind::ToPublicApi(Enum const & val)
{
    switch (val)
    {
    case DllHostHostedDllKind::Unmanaged :
        return FABRIC_DLLHOST_HOSTED_DLL_KIND_UNMANAGED;
    case DllHostHostedDllKind::Managed:
        return FABRIC_DLLHOST_HOSTED_DLL_KIND_MANAGED;
    default:
        Assert::CodingError("Unknown DllHostHostedDllKind value {0}", (int)val);
    }
}

void WriteToTextWriter(/* [in] */ Common::TextWriter & w, ::FABRIC_DLLHOST_HOSTED_DLL_KIND const & val)
{
    WriteEnum(w, val);
}
