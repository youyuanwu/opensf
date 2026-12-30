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
        virtual ktl::StatusCode WriteBytes(/* [in] */ std::uint32_t size, /* [in] */ void const * source) = 0;

        virtual ktl::StatusCode WriteBytesNoCopy(/* [in] */ std::uint32_t size, /* [in] */ void const * source) = 0;

        virtual ktl::StatusCode ReadBytes(/* [in] */ std::uint32_t size, /* [out][size_is(size)] */ void * destination) = 0;

        virtual ktl::StatusCode ReadBytesNoCopy(/* [in] */ std::uint32_t index, /* [out] */ FabricIOBuffer & buffer);

        virtual ktl::StatusCode GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData) = 0;

        virtual ktl::StatusCode GetAllBuffers(/* [out] */ FabricIOBuffer* bufferArray, /* [in][out] */ size_t & count) const = 0;

        virtual ktl::StatusCode Seek(/* [in] */ std::uint32_t position) = 0;

        virtual ktl::StatusCode SeekToEnd() = 0;

        virtual std::uint32_t get_Position() const = 0;

        // Returns the current size of the stream, i.e. the total max bytes 
        // written so far, irrespective of internal allocation sizes.
        virtual std::uint32_t Size() const = 0;

        virtual ktl::StatusCode AddCompletionCallback(/* [in] */ FabricCompletionCallback completionCallback, /* [in] */ void * state) = 0;

        virtual ktl::StatusCode InvokeCompletionCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricStream, IKBaseDeleter<IFabricStream>> IFabricStreamUPtr;
}
