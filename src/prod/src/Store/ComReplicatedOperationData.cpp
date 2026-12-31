// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComBaseImports.h"
import opensf.fabrictypes;
import opensf.fabricruntime;
#include "Common/KtlFabricSerializer.h"
#include "ComReplicatedOperationData.h"

import std;

using Common::ComUtility;
using Common::ErrorCode;
using Common::KtlFabricSerializer;

namespace Store
{
    ComReplicatedOperationData::ComReplicatedOperationData(
        Serialization::IFabricSerializableStreamUPtr streamUPtr)
        : streamUPtr_(std::move(streamUPtr))
        , initialized_()
        , totalSize_(0)
        , buffers_()
    {
        InitBuffers();
    }

    void ComReplicatedOperationData::InitBuffers()
    {
        ErrorCode error;

        if (streamUPtr_)
        {
            Common::Win32ULong size = 0;
            error = KtlFabricSerializer::GetOperationBuffersFromSerializableStream(
                streamUPtr_,
                buffers_,
                size);
            totalSize_ = size;
        }

        // We consider streamUPtr_ = NULL as success to represent an empty operation
        initialized_ = error;
    }
       
    HRESULT STDMETHODCALLTYPE ComReplicatedOperationData::GetData(/* [out] */ ULONG * count, /* [out] */ FABRIC_OPERATION_DATA_BUFFER const ** buffers)
    {
        if (count == NULL || buffers == NULL)
        {
            return ComUtility::OnPublicApiReturn(E_POINTER);
        }

        if (initialized_.IsSuccess())
        {
            if (!std::in_range<ULONG>(buffers_.size()))
            {
                return ComUtility::OnPublicApiReturn(opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow));
            }

            *count = static_cast<ULONG>(buffers_.size());
            *buffers = buffers_.data();
        }

        return ComUtility::OnPublicApiReturn(initialized_.ToHResult());
    }    
}
