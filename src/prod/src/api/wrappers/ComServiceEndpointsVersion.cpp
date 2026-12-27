// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"

import opensf.servicemodel.failover;

#include "api/definitions/IServiceEndpointsVersion.h"
#include "api/wrappers/ComServiceEndpointsVersion.h"

using namespace Common;
using namespace Api;

ComServiceEndpointsVersion::ComServiceEndpointsVersion()
    : impl_()
{
}

ComServiceEndpointsVersion::ComServiceEndpointsVersion(IServiceEndpointsVersionPtr const & impl)
    : impl_(impl)
{
}

HRESULT STDMETHODCALLTYPE ComServiceEndpointsVersion::Compare(
    __in /* [in] */ IFabricServiceEndpointsVersion * other,
    __out /* [out, retval] */ LONG * result)
{
    if (other == NULL || result == NULL) { return E_POINTER; }

    ComPointer<ComServiceEndpointsVersion> comPtr;
    auto hr = other->QueryInterface(CLSID_ComServiceEndpointsVersion, comPtr.VoidInitializationAddress());
    if (FAILED(hr)) { return hr; }

    *result = impl_->Compare(*(comPtr->get_Impl().get()));

    return S_OK;
}
