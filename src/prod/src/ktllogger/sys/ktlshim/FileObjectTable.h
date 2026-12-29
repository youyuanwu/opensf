// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <atomic>

#if defined(UDRIVER) || defined(KDRIVER)
class FileObjectEntry : public KObject<FileObjectEntry>, public KShared<FileObjectEntry>   
{
    K_FORCE_SHARED(FileObjectEntry);

    friend class FileObjectTable;
    
    public:
        static NTSTATUS Create(
            KAllocator& Allocator,
            ULONG AllocationTag,
            FileObjectEntry::SPtr& FOE);
                                    
        static LONG
        Comparator(FileObjectEntry& Left, FileObjectEntry& Right) {
            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            if (Left._ObjectHolder.GetObjectId() < Right._ObjectHolder.GetObjectId())
            {
                return(-1);
            } else if (Left._ObjectHolder.GetObjectId() > Right._ObjectHolder.GetObjectId()) {
                return(+1);
            }
            return(0);
        };

        static ULONG
        GetLinksOffset() { return FIELD_OFFSET(FileObjectEntry, _TableEntry); };
        
    private:
        KTableEntry _TableEntry;
        KtlLogObjectHolder _ObjectHolder;
};
#endif

class RequestMarshallerKernel;

class FileObjectTable : public KObject<FileObjectTable>, public KShared<FileObjectTable>
{
    K_FORCE_SHARED(FileObjectTable);

    public:
        static NTSTATUS CreateAndRegisterOverlayManager(
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        static NTSTATUS StopAndUnregisterOverlayManager(
            KAllocator& Allocator,
            OverlayManager* OM = NULL
        );

#if defined(K_UseResumable)
        static ktl::Awaitable<NTSTATUS> CreateAndRegisterOverlayManagerAsync(
            KAllocator& Allocator,
            ULONG AllocationTag
        );
        
        static ktl::Awaitable<NTSTATUS> StopAndUnregisterOverlayManagerAsync(
            KAllocator& Allocator,
            OverlayManager* OM = NULL
        );
#endif
        static NTSTATUS CreateAndRegisterOverlayManagerInternal(
            KAllocator& Allocator,
            ULONG AllocationTag,
            OverlayManager::SPtr &OM
        );
        
        static VOID FileObjectTable::LookupOverlayManager(
            KAllocator& Allocator,
            OverlayManager::SPtr& GlobalOverlayManager
        );

        static std::mutex      gs_CreateStopOverlayManagerLock;
        
#if defined(UDRIVER) || defined(KDRIVER)
        static NTSTATUS Create(
            KAllocator& Allocator,
            ULONG AllocationTag,
            FileObjectTable::SPtr& FOT
        );

        VOID AddObject(
            KSharedBase& ObjectPtr,
            KSharedBase* const CloseContext,
            FileObjectEntry& FileObjectEntry,
            RequestMarshaller::OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId
            );

        NTSTATUS RemoveObject(
            ULONGLONG ObjectId
        );

        NTSTATUS LookupObject(
            ULONGLONG ObjectId,
            KtlLogObjectHolder& ObjectHolder
        );

        PVOID LookupObjectPointer(
            ULONGLONG ObjectId
        );

        inline KtlLogManagerKernel::SPtr GetLogManager()
        {
            return(_LogManager);
        }

        inline VOID ResetLogManager(
            )
        {
            _LogManager = nullptr;
        }

        NTSTATUS AddRequest(
            RequestMarshallerKernel* Request
        );

        VOID RemoveRequest(
            RequestMarshallerKernel* Request
        );

        VOID CancelAllRequests(
        );

        VOID FindRequest(
            ULONGLONG RequestId,
            KSharedPtr<RequestMarshallerKernel>& Request
            );

        NTSTATUS AddIoBufferElement(
            KIoBufferElementKernel& Element
        );

        VOID RemoveIoBufferElement(
            KIoBufferElementKernel& Element
        );
        VOID WaitForAllIoBufferElements(
        );
                        
        VOID ClearObjects(
        );

        ULONGLONG GetNextObjectIdIndex()
        {
            ULONGLONG objectIdIndex = 0;
            
            objectIdIndex = (ULONGLONG)++_ObjectIdIndex;
            if (objectIdIndex == 0)
            {
                objectIdIndex = (ULONGLONG)++_ObjectIdIndex;
                KInvariant(objectIdIndex != 0);
            }
            
            return(objectIdIndex);
        }

        inline OverlayManager::SPtr& GetOverlayManager()
        {
            KInvariant(_OverlayManager);
            return(_OverlayManager);
        }

    private:
        std::mutex _Lock;
        FileObjectEntry::SPtr _LookupKey;
        KNodeTable<FileObjectEntry> _Table;

        OverlayManager::SPtr _OverlayManager;
        
        std::atomic<ULONGLONG> _ObjectIdIndex;
        KtlLogManagerKernel::SPtr _LogManager;

        ActiveList<RequestMarshallerKernel, ULONGLONG> _RequestList;
        std::mutex _RequestLock;

        std::atomic<LONGLONG> _IoBufferElementsSize{0};
        ActiveList<KIoBufferElementKernel, ULONGLONG> _IoBufferElementList;
        std::mutex _IoBufferElementLock;

    public:
#if DBG
        inline VOID IncrementPinMemoryFailureCount()
        {
            _OverlayManager->IncrementPinMemoryFailureCount();
        }
#endif
        inline LONGLONG IncrementPinnedIoBufferUsage(
            ULONG IoBufferElementSize
            )
        {
            return(_OverlayManager->IncrementPinnedIoBufferUsage(IoBufferElementSize));
        }

        inline LONGLONG DecrementPinnedIoBufferUsage(
            ULONG IoBufferElementSize
            )
        {
            return(_OverlayManager->DecrementPinnedIoBufferUsage(IoBufferElementSize));
        }

        inline LONGLONG GetPinnedIoBufferLimit()
        {
            return(_OverlayManager->GetPinnedIoBufferLimit());
        }

        inline LONGLONG GetPinnedIoBufferUsage()
        {
            return(_OverlayManager->GetPinnedIoBufferUsage());
        }

        inline BOOLEAN IsPinnedIoBufferUsageOverLimit()
        {
            return(_OverlayManager->IsPinnedIoBufferUsageOverLimit());
        }
#endif
};


