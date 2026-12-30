// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AdapterTypes.h"
#include "KComUtility.h"

import std;

using namespace Ktl::Com;

HRESULT 
KComUtility::ToHRESULT(NTSTATUS FromNtStatus)
{
    if (FromNtStatus == STATUS_SUCCESS)
    {
        return S_OK;
    }

    if (!ktl::status::succeeded(FromNtStatus))
    {
        switch (FromNtStatus)
        {
            case B_STATUS_RECORD_NOT_EXIST:
                return FABRIC_E_KEY_NOT_FOUND;
            case B_STATUS_RECORD_EXISTS:
                return E_INVALIDARG;
            case B_STATUS_IDEMPOTENCE:
                return FABRIC_E_INVALID_OPERATION;
            case K_STATUS_SHUTDOWN_PENDING:
                return FABRIC_E_OBJECT_CLOSED;
            case STATUS_TIMEOUT:
                return FABRIC_E_TIMEOUT;
            case STATUS_CANCELLED:
                return E_ABORT;
            case STATUS_INSUFFICIENT_RESOURCES:
                return E_OUTOFMEMORY;
            case STATUS_INVALID_PARAMETER:
                return E_INVALIDARG;
        }

        // The Linux COM boundary passes unmapped failure codes through unchanged.
        return static_cast<HRESULT>(FromNtStatus);
    }

    return opensf::win32::FromNt(FromNtStatus);
}
