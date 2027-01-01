// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
class FileObjectTable;

class OpenCloseDriver : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(OpenCloseDriver);

    public:
        static ktl::StatusCode Create(
            /* [out] */ OpenCloseDriver::SPtr& Context,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );
        
        virtual void StartOpenDevice(
            /* [in] */ const KStringView& FileName,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual void StartWaitForCloseDevice(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
        
        virtual void SignalCloseDevice(
        ) = 0;
        
        virtual void PostCloseCompletion(
        ) = 0;       

        virtual FileObjectTable* GetFileObjectTable(
        ) = 0;

#ifdef UDRIVER
		virtual void* GetKernelPointerFromObjectId(
		    /* [in] */ std::uint64_t ObjectId
        ) = 0;		
#endif
};

class DevIoControlUser : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(DevIoControlUser);

    public:
        static ktl::StatusCode Create(
            /* [out] */ DevIoControlUser::SPtr& Context,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );
        
        virtual void StartDeviceIoControl(
            /* [in] */ OpenCloseDriver::SPtr& OpenCloseHandle,
            /* [in] */ std::uint32_t Ioctl,
            /* [in] */ KBuffer::SPtr InKBuffer,
            /* [in] */ std::uint32_t InBufferSize,
            /* [in][optional] */ KBuffer::SPtr OutKBuffer,
            /* [in] */ std::uint32_t OutBufferSize,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual std::uint32_t GetOutBufferSize() = 0;

        virtual void SetRetryCount(
            /* [in] */ std::uint32_t MaxRetries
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
        virtual std::byte* GetBuffer() = 0;

        virtual void Initialize(
            /* [in] */ std::byte* Buffer,
            /* [in] */ std::uint32_t InBufferSize,
            /* [in] */ std::uint32_t OutBufferSize
        ) = 0;
        
        virtual void CompleteRequest(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ std::uint32_t OutBufferSize
        ) = 0;
};
