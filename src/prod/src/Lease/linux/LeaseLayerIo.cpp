// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LeaseTypes.h"

import std;
import opensf.os.error;
import opensf.common.tracing;

NTSTATUS WdfRequestRetrieveInputBuffer(
    WDFREQUEST & Request,
    size_t MinimumRequiredSize,
    PVOID* Buffer,
    size_t* Length)
{
    if (Request->inputLength < MinimumRequiredSize)
    {
        return STATUS_INVALID_PARAMETER;
    }

    *Buffer = Request->input;
    if(Length)
    {
        *Length = MinimumRequiredSize;
    }

    return STATUS_SUCCESS;
}

NTSTATUS WdfRequestRetrieveOutputBuffer(
    WDFREQUEST & Request,
    size_t MinimumRequiredSize,
    PVOID* Buffer,
    size_t* Length)
{
    if (Request->outputCapacity < MinimumRequiredSize)
    {
        return STATUS_INVALID_PARAMETER;
    }
    
    *Buffer = Request->output;
    if(Length)
    {
        *Length = MinimumRequiredSize;
    }

    return STATUS_SUCCESS;
}

NTSTATUS DeviceIoControl(
  DWORD        dwIoControlCode,
  LPVOID       lpInBuffer,
  DWORD        nInBufferSize,
  LPVOID       lpOutBuffer,
  DWORD        nOutBufferSize,
  LPDWORD      lpBytesReturned)
{
    auto wdfRequest = std::make_shared<WdfRequest>(
        lpInBuffer,
        nInBufferSize,
        lpOutBuffer,
        nOutBufferSize);

    auto status =  LeaseLayerEvtIoDeviceControl(
        wdfRequest,
        nOutBufferSize,
        nInBufferSize,
        dwIoControlCode);

    *lpBytesReturned = wdfRequest->outputLength;

    if (!ktl::status::succeeded(status))
    {
        switch (status)
        {
        case STATUS_INVALID_PARAMETER:
            opensf::os::set_last_error(opensf::win32::InvalidParameter);
            break;
        case (NTSTATUS)STATUS_INVALID_HANDLE:
            opensf::os::set_last_error(opensf::win32::InvalidHandle);
            break;
        }
    }

    return status;
}

BOOL IsLeaseLayerInitialized()
/*++
 
Routine Description:
 
    Check to see if the user mode lease layer has been successfully initialized.

Return Value:
    
    TRUE if the handle to the device is not NULL.

--*/
{
    return true;
}

VOID InitializeLeaseLayer()
{
    //LINUXTODO
}
