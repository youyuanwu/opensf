// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ikbase.h"

namespace Serialization
{
    __interface IFabricStream : public IKBase
    {
        virtual NTSTATUS WriteBytes(ULONG size, VOID const * source) = 0;

        virtual NTSTATUS WriteBytesNoCopy(ULONG size, VOID const * source) = 0;

        virtual NTSTATUS ReadBytes(ULONG size, /* size elements */ VOID * destination) = 0;

        virtual NTSTATUS ReadBytesNoCopy(ULONG index, FabricIOBuffer & buffer);

        virtual NTSTATUS GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) = 0;

        virtual NTSTATUS GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const = 0;

        virtual NTSTATUS Seek(ULONG position) = 0;

        virtual NTSTATUS SeekToEnd() = 0;

        virtual ULONG get_Position() const = 0;

        // Returns the current size of the stream, i.e. the total max bytes 
        // written so far, irrespective of internal allocation sizes.
        virtual ULONG Size() const = 0;

        virtual NTSTATUS AddCompletionCallback(FabricCompletionCallback completionCallback, VOID * state) = 0;

        virtual NTSTATUS InvokeCompletionCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricStream, IKBaseDeleter<IFabricStream>> IFabricStreamUPtr;
}
