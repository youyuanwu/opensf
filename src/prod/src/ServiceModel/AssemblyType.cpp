// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/AssemblyType.h"
#include "Common/AssertWF.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "ServiceModel/PublicFabricTypes.h"

import opensf.common.formatting;

using namespace Common;
using namespace ServiceModel;

void DllHostHostedDllKind::WriteToTextWriter(TextWriter & w, Enum const & val)
{
    WriteEnum(w, val);
}

ErrorCode DllHostHostedDllKind::FromPublicApi(FABRIC_DLLHOST_HOSTED_DLL_KIND const & publicVal, __out Enum & val)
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
        return ErrorCode::FromHResult(E_INVALIDARG);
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

void WriteToTextWriter(__in Common::TextWriter & w, ::FABRIC_DLLHOST_HOSTED_DLL_KIND const & val)
{
    WriteEnum(w, val);
}
