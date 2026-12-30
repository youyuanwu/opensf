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
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ FileObjectEntry::SPtr& FOE);
                                    
        static std::int32_t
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

        static std::uint32_t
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
        static ktl::StatusCode CreateAndRegisterOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        static ktl::StatusCode StopAndUnregisterOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [in][optional] */ OverlayManager* OM = NULL
        );

#if defined(K_UseResumable)
        static ktl::Awaitable<ktl::StatusCode> CreateAndRegisterOverlayManagerAsync(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );
        
        static ktl::Awaitable<ktl::StatusCode> StopAndUnregisterOverlayManagerAsync(
            /* [in] */ KAllocator& Allocator,
            /* [in][optional] */ OverlayManager* OM = NULL
        );
#endif
        static ktl::StatusCode CreateAndRegisterOverlayManagerInternal(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ OverlayManager::SPtr &OM
        );
        
        static void FileObjectTable::LookupOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [out] */ OverlayManager::SPtr& GlobalOverlayManager
        );

        static std::mutex      gs_CreateStopOverlayManagerLock;
        
#if defined(UDRIVER) || defined(KDRIVER)
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ FileObjectTable::SPtr& FOT
        );

        void AddObject(
            /* [in] */ KSharedBase& ObjectPtr,
            /* [in][optional] */ KSharedBase* const CloseContext,
            /* [in] */ FileObjectEntry& FileObjectEntry,
            /* [in] */ RequestMarshaller::OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId
            );

        ktl::StatusCode RemoveObject(
            /* [in] */ std::uint64_t ObjectId
        );

        ktl::StatusCode LookupObject(
            /* [in] */ std::uint64_t ObjectId,
            /* [out] */ KtlLogObjectHolder& ObjectHolder
        );

        void* LookupObjectPointer(
            /* [in] */ std::uint64_t ObjectId
        );

        inline KtlLogManagerKernel::SPtr GetLogManager()
        {
            return(_LogManager);
        }

        inline void ResetLogManager(
            )
        {
            _LogManager = nullptr;
        }

        ktl::StatusCode AddRequest(
            /* [in] */ RequestMarshallerKernel* Request
        );

        void RemoveRequest(
            /* [in] */ RequestMarshallerKernel* Request
        );

        void CancelAllRequests(
        );

        void FindRequest(
            /* [in] */ std::uint64_t RequestId,
            /* [out] */ KSharedPtr<RequestMarshallerKernel>& Request
            );

        ktl::StatusCode AddIoBufferElement(
            /* [in] */ KIoBufferElementKernel& Element
        );

        void RemoveIoBufferElement(
            /* [in] */ KIoBufferElementKernel& Element
        );
        void WaitForAllIoBufferElements(
        );
                        
        void ClearObjects(
        );

        std::uint64_t GetNextObjectIdIndex()
        {
            std::uint64_t objectIdIndex = 0;
            
            objectIdIndex = (std::uint64_t)++_ObjectIdIndex;
            if (objectIdIndex == 0)
            {
                objectIdIndex = (std::uint64_t)++_ObjectIdIndex;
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
        
        std::atomic<std::uint64_t> _ObjectIdIndex;
        KtlLogManagerKernel::SPtr _LogManager;

        ActiveList<RequestMarshallerKernel, std::uint64_t> _RequestList;
        std::mutex _RequestLock;

        std::atomic<std::int64_t> _IoBufferElementsSize{0};
        ActiveList<KIoBufferElementKernel, std::uint64_t> _IoBufferElementList;
        std::mutex _IoBufferElementLock;

    public:
#if DBG
        inline void IncrementPinMemoryFailureCount()
        {
            _OverlayManager->IncrementPinMemoryFailureCount();
        }
#endif
        inline std::int64_t IncrementPinnedIoBufferUsage(
            /* [in] */ std::uint32_t IoBufferElementSize
            )
        {
            return(_OverlayManager->IncrementPinnedIoBufferUsage(IoBufferElementSize));
        }

        inline std::int64_t DecrementPinnedIoBufferUsage(
            /* [in] */ std::uint32_t IoBufferElementSize
            )
        {
            return(_OverlayManager->DecrementPinnedIoBufferUsage(IoBufferElementSize));
        }

        inline std::int64_t GetPinnedIoBufferLimit()
        {
            return(_OverlayManager->GetPinnedIoBufferLimit());
        }

        inline std::int64_t GetPinnedIoBufferUsage()
        {
            return(_OverlayManager->GetPinnedIoBufferUsage());
        }

        inline bool IsPinnedIoBufferUsageOverLimit()
        {
            return(_OverlayManager->IsPinnedIoBufferUsageOverLimit());
        }
#endif
};


