// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <vector>

namespace Serialization
{
    class FabricStream : public IFabricStream, public KObject<FabricStream>
    {
    public:
        typedef KUniquePtr<IFabricStream, IKBaseDeleter<IFabricStream>> UPtr;

        static ktl::StatusCode Create(/* [out] */ IFabricStream ** outPtr, std::uint32_t maxGrowBy = 0);

        static ktl::StatusCode Create(/* [out] */ IFabricStream ** outPtr, /* [in] */ KMemChannel::UPtr && byteStream, /* [in] */ std::vector<FabricIOBuffer> extensionBuffers = {});

        ktl::StatusCode QueryInterface(
             /* [in] */ opensf::guid&  InterfaceId,
            /* [out] */ void **Interface
            ) override;

        std::int32_t AddRef() override;

        std::int32_t Release() override;

        ktl::StatusCode WriteBytes(/* [in] */ std::uint32_t size, /* [in] */ void const * source) override;

        ktl::StatusCode WriteBytesNoCopy(/* [in] */ std::uint32_t size, /* [in] */ void const * source) override;

        ktl::StatusCode ReadBytes(/* [in] */ std::uint32_t size, /* [out] */ void * destination) override;

        ktl::StatusCode ReadBytesNoCopy(/* [in] */ std::uint32_t index, /* [out] */ FabricIOBuffer & buffer) override;

        ktl::StatusCode GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData) override;

        ktl::StatusCode GetAllBuffers(/* [out] */ FabricIOBuffer* bufferArray, /* [in][out] */ size_t & count) const override;

        ktl::StatusCode Seek(/* [in] */ std::uint32_t position) override;

        ktl::StatusCode SeekToEnd() override;

        std::uint32_t get_Position() const override;

        std::uint32_t Size() const override;

        ktl::StatusCode AddCompletionCallback(/* [in] */ FabricCompletionCallback completionCallback, /* [in] */ void * state) override;

        ktl::StatusCode InvokeCompletionCallbacks() override;

        ~FabricStream();

    private:

        FabricStream(std::uint32_t maxGrowBy = 0);

        FabricStream(/* [in] */ KMemChannel::UPtr && byteStream, /* [in] */ std::vector<FabricIOBuffer> && extensionBuffers);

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
