// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"

import std;
import opensf.servicemodel.naming;

#include "api/definitions/IPropertyBatchResult.h"
#include "api/wrappers/ComNamedProperty.h"
#include "api/wrappers/ComPropertyBatchResult.h"

using namespace std;
using namespace Common;
using namespace Api;
using namespace Naming;

ComPropertyBatchResult::ComPropertyBatchResult(
    IPropertyBatchResultPtr const& impl)
    : ComUnknownBase()
    , impl_(impl)
{
}

HRESULT STDMETHODCALLTYPE ComPropertyBatchResult::GetProperty(
    ULONG operationIndexInRequest,
    /* [out] */ IFabricPropertyValueResult ** property)
{
    if (property == NULL)
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    NamePropertyResult result;
    auto error = impl_->GetProperty(operationIndexInRequest, result);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto comPointer = make_com<ComNamedProperty>(std::move(result));
    *property = comPointer.DetachNoRelease();
    return S_OK;
}
