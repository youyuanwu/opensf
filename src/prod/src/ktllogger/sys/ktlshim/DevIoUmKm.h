// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

class FileObjectTable;

class OpenCloseDriver : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(OpenCloseDriver);

    public:
        static ktl::StatusCode Create(
            OpenCloseDriver::SPtr& Context,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );
        
        virtual void StartOpenDevice(
            const KStringView& FileName,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual void StartWaitForCloseDevice(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
        
        virtual void SignalCloseDevice(
        ) = 0;
        
        virtual void PostCloseCompletion(
        ) = 0;       

        virtual FileObjectTable* GetFileObjectTable(
        ) = 0;

#ifdef UDRIVER
		virtual void* GetKernelPointerFromObjectId(
		    std::uint64_t ObjectId
        ) = 0;		
#endif
};

class DevIoControlUser : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(DevIoControlUser);

    public:
        static ktl::StatusCode Create(
            DevIoControlUser::SPtr& Context,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );
        
        virtual void StartDeviceIoControl(
            OpenCloseDriver::SPtr& OpenCloseHandle,
            std::uint32_t Ioctl,
            KBuffer::SPtr InKBuffer,
            std::uint32_t InBufferSize,
            KBuffer::SPtr OutKBuffer,
            std::uint32_t OutBufferSize,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual std::uint32_t GetOutBufferSize() = 0;

        virtual void SetRetryCount(
            std::uint32_t MaxRetries
        ) = 0;
        
    public:
        KBuffer::SPtr _KBuffer;
        
};


class DevIoControlKernel abstract : public KObject<DevIoControlKernel>, public KShared<DevIoControlKernel>
{
    K_FORCE_SHARED_WITH_INHERITANCE(DevIoControlKernel);

    public:
        virtual std::uint32_t GetInBufferSize() = 0;
        virtual std::uint32_t GetOutBufferSize() = 0;
        virtual std::uint8_t* GetBuffer() = 0;

        virtual void Initialize(
            std::uint8_t* Buffer,
            std::uint32_t InBufferSize,
            std::uint32_t OutBufferSize
        ) = 0;
        
        virtual void CompleteRequest(
            ktl::StatusCode Status,
            std::uint32_t OutBufferSize
        ) = 0;
};
