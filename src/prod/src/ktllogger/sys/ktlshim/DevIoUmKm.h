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
        static NTSTATUS Create(
            OpenCloseDriver::SPtr& Context,
            KAllocator& Allocator,
            ULONG AllocationTag
        );
        
        virtual VOID StartOpenDevice(
            const KStringView& FileName,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual VOID StartWaitForCloseDevice(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
        
        virtual VOID SignalCloseDevice(
        ) = 0;
        
        virtual VOID PostCloseCompletion(
        ) = 0;       

        virtual FileObjectTable* GetFileObjectTable(
        ) = 0;

#ifdef UDRIVER
		virtual PVOID GetKernelPointerFromObjectId(
		    ULONGLONG ObjectId
        ) = 0;		
#endif
};

class DevIoControlUser : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(DevIoControlUser);

    public:
        static NTSTATUS Create(
            DevIoControlUser::SPtr& Context,
            KAllocator& Allocator,
            ULONG AllocationTag
        );
        
        virtual VOID StartDeviceIoControl(
            OpenCloseDriver::SPtr& OpenCloseHandle,
            ULONG Ioctl,
            KBuffer::SPtr InKBuffer,
            ULONG InBufferSize,
            KBuffer::SPtr OutKBuffer,
            ULONG OutBufferSize,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        ) = 0;
            
        virtual ULONG GetOutBufferSize() = 0;

        virtual VOID SetRetryCount(
            ULONG MaxRetries
        ) = 0;
        
    public:
        KBuffer::SPtr _KBuffer;
        
};


class DevIoControlKernel abstract : public KObject<DevIoControlKernel>, public KShared<DevIoControlKernel>
{
    K_FORCE_SHARED_WITH_INHERITANCE(DevIoControlKernel);

    public:
        virtual ULONG GetInBufferSize() = 0;
        virtual ULONG GetOutBufferSize() = 0;
        virtual PUCHAR GetBuffer() = 0;

        virtual VOID Initialize(
            PUCHAR Buffer,
            ULONG InBufferSize,
            ULONG OutBufferSize
        ) = 0;
        
        virtual VOID CompleteRequest(
            NTSTATUS Status,
            ULONG OutBufferSize
        ) = 0;
};
