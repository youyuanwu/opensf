// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Serialization
{
    class FabricStream : public IFabricStream, public KObject<FabricStream>
    {
    public:
        typedef KUniquePtr<IFabricStream, IKBaseDeleter<IFabricStream>> UPtr;

        static ktl::StatusCode Create(IFabricStream ** outPtr, std::uint32_t maxGrowBy = 0);

        static ktl::StatusCode Create(IFabricStream ** outPtr, KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> extensionBuffers = {});

        virtual ktl::StatusCode QueryInterface(
             opensf::guid&  InterfaceId,
            void **Interface
            );

        virtual std::int32_t AddRef();

        virtual std::int32_t Release();

        virtual ktl::StatusCode WriteBytes(std::uint32_t size, void const * source);

        virtual ktl::StatusCode WriteBytesNoCopy(std::uint32_t size, void const * source);

        virtual ktl::StatusCode ReadBytes(std::uint32_t size, void * destination);

        virtual ktl::StatusCode ReadBytesNoCopy(std::uint32_t index, FabricIOBuffer & buffer);

        ktl::StatusCode GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) override;

        ktl::StatusCode GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const override;

        virtual ktl::StatusCode Seek(std::uint32_t position);

        virtual ktl::StatusCode SeekToEnd();

        virtual std::uint32_t get_Position() const;

        std::uint32_t Size() const override;

        virtual ktl::StatusCode AddCompletionCallback(FabricCompletionCallback completionCallback, void * state);

        virtual ktl::StatusCode InvokeCompletionCallbacks();

        ~FabricStream();

    private:

        FAILABLE FabricStream(std::uint32_t maxGrowBy = 0);

        FAILABLE FabricStream(KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> && extensionBuffers);

        KMemChannel::UPtr byteStream_;
        std::uint32_t regularDataCursor_;
        std::uint32_t extensionDataCursor_;
        std::atomic<std::int32_t> RefCount_;
        bool cursorOnExtensionData_;

        struct _CallbackInfo
        {
            FabricCompletionCallback callback_;
            void * state_;

            void Invoke()
            {
                this->callback_(this->state_);
            }
        };

        std::vector<FabricIOBuffer> extensionBuffers_;
        std::vector<_CallbackInfo> completionCallbacks_;
    };
}
