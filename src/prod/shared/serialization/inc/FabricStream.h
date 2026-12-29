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

        static NTSTATUS Create(IFabricStream ** outPtr, ULONG maxGrowBy = 0);

        static NTSTATUS Create(IFabricStream ** outPtr, KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> extensionBuffers = {});

        virtual NTSTATUS QueryInterface(
             GUID&  InterfaceId,
            VOID **Interface
            );

        virtual LONG AddRef();

        virtual LONG Release();

        virtual NTSTATUS WriteBytes(ULONG size, VOID const * source);

        virtual NTSTATUS WriteBytesNoCopy(ULONG size, VOID const * source);

        virtual NTSTATUS ReadBytes(ULONG size, VOID * destination);

        virtual NTSTATUS ReadBytesNoCopy(ULONG index, FabricIOBuffer & buffer);

        NTSTATUS GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) override;

        NTSTATUS GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const override;

        virtual NTSTATUS Seek(ULONG position);

        virtual NTSTATUS SeekToEnd();

        virtual ULONG get_Position() const;

        ULONG Size() const override;

        virtual NTSTATUS AddCompletionCallback(FabricCompletionCallback completionCallback, VOID * state);

        virtual NTSTATUS InvokeCompletionCallbacks();

        ~FabricStream();

    private:

        FAILABLE FabricStream(ULONG maxGrowBy = 0);

        FAILABLE FabricStream(KMemChannel::UPtr && byteStream, std::vector<FabricIOBuffer> && extensionBuffers);

        KMemChannel::UPtr byteStream_;
        ULONG regularDataCursor_;
        ULONG extensionDataCursor_;
        std::atomic<LONG> RefCount_;
        bool cursorOnExtensionData_;

        struct _CallbackInfo
        {
            FabricCompletionCallback callback_;
            VOID * state_;

            void Invoke()
            {
                this->callback_(this->state_);
            }
        };

        std::vector<FabricIOBuffer> extensionBuffers_;
        std::vector<_CallbackInfo> completionCallbacks_;
    };
}
