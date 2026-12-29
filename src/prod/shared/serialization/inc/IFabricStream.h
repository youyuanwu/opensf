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
        virtual ktl::StatusCode WriteBytes(std::uint32_t size, void const * source) = 0;

        virtual ktl::StatusCode WriteBytesNoCopy(std::uint32_t size, void const * source) = 0;

        virtual ktl::StatusCode ReadBytes(std::uint32_t size, /* size elements */ void * destination) = 0;

        virtual ktl::StatusCode ReadBytesNoCopy(std::uint32_t index, FabricIOBuffer & buffer);

        virtual ktl::StatusCode GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) = 0;

        virtual ktl::StatusCode GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const = 0;

        virtual ktl::StatusCode Seek(std::uint32_t position) = 0;

        virtual ktl::StatusCode SeekToEnd() = 0;

        virtual std::uint32_t get_Position() const = 0;

        // Returns the current size of the stream, i.e. the total max bytes 
        // written so far, irrespective of internal allocation sizes.
        virtual std::uint32_t Size() const = 0;

        virtual ktl::StatusCode AddCompletionCallback(FabricCompletionCallback completionCallback, void * state) = 0;

        virtual ktl::StatusCode InvokeCompletionCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricStream, IKBaseDeleter<IFabricStream>> IFabricStreamUPtr;
}
