/*++

Module Name:

    kreadcache.cpp

Abstract:

    This file contains the implementations of the KReadCache code.

Author:

    Norbert P. Kusters (norbertk) 9-Dec-2010

Environment:

    Kernel mode and User mode

Notes:

Revision History:

--*/

#include <thread>
#include <ktl.h>
#include <ktrace.h>


KReadCache::~KReadCache(
    )
{
    CacheItem* item;

    for (;;) {

        item = _RangeSorted.First();

        if (!item) {
            break;
        }

        item->Remove();

        _delete(item);
    }
}

KReadCache::KReadCache(
    /* [in] */ std::uint64_t TotalCacheSize,
    /* [in] */ std::uint64_t TargetBurstCacheSize,
    /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
    /* [in] */ std::uint32_t AllocationTag
    ) :
    _RangeCompare(&CacheItem::RangeCompare),
    _LruKCompare(&CacheItem::LruKCompare),
    _RangeSorted(FIELD_OFFSET(CacheItem, RangeTableEntry), _RangeCompare),
    _LruList(FIELD_OFFSET(CacheItem, LruListEntry)),
    _LruKSorted(FIELD_OFFSET(CacheItem, LruKTableEntry), _LruKCompare)
{
    Initialize(TotalCacheSize, TargetBurstCacheSize, CorrelatedReferenceTimeoutInSeconds, AllocationTag);
}

ktl::StatusCode
KReadCache::Create(
    /* [in] */ std::uint64_t TotalCacheSize,
    /* [in] */ std::uint64_t TargetBurstCacheSize,
    /* [out] */ KReadCache::SPtr& ReadCache,
    /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine creates a new read cache and returns a reference to it.

Arguments:

    TotalCacheSize                      - Supplies the total cache size.

    TargetBurstCacheSize                - Supplies the target burst cache size.

    ReadCache                           - Returns the read cache.

    CorrelatedReferenceTimeoutInSeconds - For the LRU-k algorithm, a touch doesn't count if it is within this timeout of the
                                            last recorded touch.

    AllocationTag                       - Supplies the allocation tag.

    Allocator                           - Supplies, optionally, the allocator.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    KReadCache* readCache;
    ktl::StatusCode status;

    readCache = _new(AllocationTag, Allocator) KReadCache(TotalCacheSize, TargetBurstCacheSize,
            CorrelatedReferenceTimeoutInSeconds, AllocationTag);

    if (!readCache) {
        return ktl::status::insufficient_resources;
    }

    status = readCache->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(readCache);
        return status;
    }

    ReadCache = readCache;

    return ktl::status::success;
}

void
KReadCache::SetCacheSize(
    /* [in] */ std::uint64_t TotalCacheSize,
    /* [in] */ std::uint64_t TargetBurstCacheSize
    )

/*++

Routine Description:

    This routine will set the total and target burst cache sizes to the given values.  If the values are smaller than the
    current values then all of the memory is released synchronously with this call.

Arguments:

    TotalCacheSize          - Supplies the total cache size.

    TargetBurstCacheSize    - Supplies the target burst cache size.

Return Value:

    None.

--*/

{
    CacheItemList deleteList(FIELD_OFFSET(CacheItem, LruListEntry));

    _SpinLock.lock();

    _TotalCacheSize = TotalCacheSize;
    _TargetBurstCacheSize = TargetBurstCacheSize;

    AdjustCacheUsage(deleteList);

    _SpinLock.unlock();

    DeleteCacheItems(deleteList);
}

void
KReadCache::QueryCacheSize(
    /* [out] */ std::uint64_t& TotalCacheSize,
    /* [out] */ std::uint64_t& TargetBurstCacheSize
    )

/*++

Routine Description:

    This routine will return the current maximum cache values for the burst and long term caches.

Arguments:

    TotalCacheSize          - Returns the total cache size.

    TargetBurstCacheSize    - Returns the target burst cache size.

Return Value:

    None.

--*/

{
    _SpinLock.lock();

    TotalCacheSize = _TotalCacheSize;
    TargetBurstCacheSize = _TargetBurstCacheSize;

    _SpinLock.unlock();
}

void
KReadCache::QueryCacheUsage(
    /* [out] */ std::uint64_t& TotalCacheUsage,
    /* [out] */ std::uint64_t& BurstCacheUsage
    )

/*++

Routine Description:

    This routine will return the current amounts in used for the burst and long term caches.

Arguments:

    TotalCacheUsage - Returns the total cache usage.

    BurstCacheUsage - Returns the burst cache usage.

Return Value:

    None.

--*/

{
    _SpinLock.lock();

    TotalCacheUsage = _CurrentCacheSize;
    BurstCacheUsage = _CurrentBurstCacheSize;

    _SpinLock.unlock();
}

ktl::StatusCode
KReadCache::Add(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in][out] */ KIoBufferElement& IoBufferElement
    )

/*++

Routine Description:

    This routine will add a new element to the cache.  New element always enter the cache in the burst part of the cache.
    After this the cache is adjusted so that the burst and long term parts stay below the required threshold.

Arguments:

    FileId          - Supplies the file id of the memory about to be cached.

    FileOffset      - Supplies the file offset of the memory about to be cached.

    IoBufferElement - Supplies the memory to be cached.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    CacheItem* newCacheItem = NULL;
    CacheItemList deleteList(FIELD_OFFSET(CacheItem, LruListEntry));

    //
    // Create a new node to add to the table.
    //

    newCacheItem = _new(_AllocationTag, GetThisAllocator()) CacheItem(*this, FileId, FileOffset, IoBufferElement);

    if (!newCacheItem) {
        return ktl::status::insufficient_resources;
    }

    _SpinLock.lock();

    //
    // Remove any entries currently in the range.
    //

    RemoveRangeHelper(FileId, FileOffset, IoBufferElement.QuerySize(), deleteList);

    //
    // Insert the item into the cache.
    //

    newCacheItem->Insert();

    //
    // Check limits and purge.
    //

    AdjustCacheUsage(deleteList);

    _SpinLock.unlock();

    DeleteCacheItems(deleteList);

    return ktl::status::success;
}

bool
KReadCache::Query(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [out] */ std::uint64_t& ActualFileOffset,
    /* [out] */ KIoBufferElement::SPtr& IoBufferElement
    )

/*++

Routine Description:

    This routine searches the cache for a cache item that includes the given offset for the given file.

Arguments:

    FileId              - Supplies the file id.

    FileOffset          - Supplies the file offset.

    ActualFileOffset    - Returns the file offset for the item returned.

    IoBufferElement     - Returns the IO buffer element.

Return Value:

    FALSE   - The requested item did not exist in the cache.

    TRUE    - The requested item is returned.

--*/

{
    CacheItem searchKey(FileId, FileOffset, 1);
    CacheItem* item;

    _SpinLock.lock();

    //
    // Check the table to see if the requested item is present.
    //

    item = _RangeSorted.Lookup(searchKey);

    if (!item) {

        //
        // The requested item is not in the cache.
        //

        _SpinLock.unlock();

        return false;
    }

    //
    // Record a new touch on the cached item.
    //

    item->Touch();

    //
    // Return the found cache item.
    //

    ActualFileOffset = item->_FileOffset;

    IoBufferElement = item->_IoBufferElement;

    _SpinLock.unlock();

    return true;
}

bool
KReadCache::QueryEqualOrNext(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [out] */ std::uint64_t& CacheItemFileOffset
    )

/*++

Routine Description:

    This routine will return the start of the cache entry that contains the given file offset, or else the offset of the
    cache entry that follows the given file offset.

Arguments:

    FileId                  - Supplies the file id.

    FileOffset              - Supplies the file offset

    CacheItemFileOffset    - Returns the cache item file offset.

Return Value:

    FALSE   - No cache entry was found.

    TRUE    - A cache entry was found.

--*/

{
    CacheItem searchKey(FileId, FileOffset, 1);
    CacheItem* item;

    _SpinLock.lock();

    item = _RangeSorted.LookupEqualOrNext(searchKey);

    if (item) {
        if (item->_FileId == FileId) {
            CacheItemFileOffset = item->_FileOffset;
        } else {
            item = NULL;
        }
    }

    _SpinLock.unlock();

    return item ? true : false;
}

void
KReadCache::RemoveRange(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ std::uint64_t Length
    )

/*++

Routine Description:

    This routine removes all cache items that overlap with the given range.

Arguments:

    FileId      - Supplies the file id.

    FileOffset  - Supplies the file offset.

    Length      - Supplies the length of the range.

Return Value:

    None.

--*/

{
    CacheItemList deleteList(FIELD_OFFSET(CacheItem, LruListEntry));

    _SpinLock.lock();

    RemoveRangeHelper(FileId, FileOffset, Length, deleteList);

    _SpinLock.unlock();

    DeleteCacheItems(deleteList);
}

ktl::StatusCode
KReadCache::AllocateRegisterForEviction(
    /* [out] */ RegisterForEvictionContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new register for eviction context.

Arguments:

    Async           - Returns the new register for eviction context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    RegisterForEvictionContext* context;

    context = _new(AllocationTag, GetThisAllocator()) RegisterForEvictionContext;

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    Async = context;

    return ktl::status::success;
}

void
KReadCache::RegisterForEviction(
    /* [in][out] */ RegisterForEvictionContext& Async,
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine registers an eviction context that will be completed when the given item is taken out of the cache.

Arguments:

    Async       - Supplies the async context to use to register for eviction.

    FileId      - Supplies the file id.

    FileOffset  - Supplies the file offset.

    Completion  - Supplies the completion.

    ParentAsync - Supplies, optionally, the parent async to synchronize the completion with.

Return Value:

    FALSE   - The given cache item was not found.  The completion will not be called.

    TRUE    - The context was successfully registered.

--*/

{
    //
    // Start the eviction operation, so that it can be completed or cancelled later.
    //

    if (Async.Status() != K_STATUS_NOT_STARTED) {
        Async.Reuse();
    }

    //
    // Initialize the context.
    //

    Async.InitializeForRegister(*this, FileId, FileOffset);

    Async.Start(ParentAsync, Completion);
}

void
KReadCache::Touch(
    /* [in] */ RegisterForEvictionContext& Async
    )

/*++

Routine Description:

    This routine will register a touch for the item that is registered for eviction.

Arguments:

    Async   - Supplies the eviction registration.

Return Value:

    None.

--*/

{
    _SpinLock.lock();

    if (Async._Item) {
        Async._Item->Touch();
    }

    _SpinLock.unlock();
}

void
KReadCache::Initialize(
    /* [in] */ std::uint64_t TotalCacheSize,
    /* [in] */ std::uint64_t TargetBurstCacheSize,
    /* [in] */ std::uint32_t CorrelatedReferenceTimeoutInSeconds,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    _TotalCacheSize = TotalCacheSize;
    _TargetBurstCacheSize = TargetBurstCacheSize;
    _CorrelatedReferenceTimeout = std::chrono::seconds(CorrelatedReferenceTimeoutInSeconds);
    _AllocationTag = AllocationTag;
    _CurrentCacheSize = 0;
    _CurrentBurstCacheSize = 0;
    _CurrentSequenceNumber = 0;
}

void
KReadCache::AdjustCacheUsage(
    /* [in][out] */ CacheItemList& DeleteList
    )

/*++

Routine Description:

    This routine ensures that the cache usage is at or below the set values.

Arguments:

    DeleteList  - Supplies a list to put the deleted items on.

Return Value:

    None.

Notes:

    This function is called while holding the lock.

--*/

{
    CacheItem* item;
    bool b;

    //
    // Get rid of stuff until we are under the limit.
    //

    while (_CurrentCacheSize > _TotalCacheSize) {

        //
        // Start with the burst cache if it is above the limit.
        //

        if (_CurrentBurstCacheSize > _TargetBurstCacheSize) {

            //
            // Take a peek at the least recently used item in the burst part of the cache.
            //

            item = _LruList.PeekTail();
            KFatal(item);

            //
            // If this item is not a candidate for the LRU-k table then simply remove it.
            //

            if (!item->_TouchHistory[item->_NextTouchIndex]) {
                item->Remove();
                DeleteList.AppendTail(item);
                continue;
            }

            //
            // Since this item is a candidate for the LRU-k table, insert it there.  Transfer the size to the LRU-k cache.
            //

            _LruList.RemoveTail();
            item->_InLru = false;

            b = _LruKSorted.Insert(*item);
            KFatal(b);

            //
            // This item is no longer part of the burst cache.
            //

            _CurrentBurstCacheSize -= item->_Length;

            continue;
        }

        //
        // The burst cache is under its limit.  Take out of the LRU-k part of the cache.
        //

        item = _LruKSorted.First();
        KFatal(item);

        //
        // Remove this item from the cache.
        //

        item->Remove();

        DeleteList.AppendTail(item);
    }
}

void
KReadCache::DeleteCacheItems(
    /* [in][out] */ CacheItemList& DeleteList
    )

/*++

Routine Description:

    This routine will delete all of the items in the list.

Arguments:

    DeleteList  - Supplies the list of items to delete.

Return Value:

    None.

--*/

{
    CacheItem* item;

    while (DeleteList.Count()) {
        item = DeleteList.RemoveHead();
        _delete(item);
    }
}

void
KReadCache::RemoveRangeHelper(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ std::uint64_t Length,
    /* [in][out] */ CacheItemList& DeleteList
    )

/*++

Routine Description:

    This is the remove range logic without acquiring the lock.

Arguments:

    FileId      - Supplies the file id.

    FileOffset  - Supplies the file offset.

    Length      - Supplies the length.

    DeleteList  - Supplies the list to add the deleted cache items to.

Return Value:

    None.

--*/

{
    std::uint32_t i = 0;
    CacheItem searchKey(FileId, FileOffset, Length);
    CacheItem* item;

    //
    // Continue to remove items from the cache until none match this range.
    //

    for (;;) {

        item = _RangeSorted.Lookup(searchKey);

        if (!item) {
            break;
        }

        item->Remove();

        DeleteList.AppendTail(item);

        i++;

        if (i == 16) {

            //
            // Allow the spin lock to be taken by someone else every 16 iterations.
            //

            i = 0;
            _SpinLock.unlock();

            //
            // Also allow the processor to be taken by another thread.
            //

            std::this_thread::yield();

            _SpinLock.lock();
        }
    }
}

KReadCache::RegisterForEvictionContext::~RegisterForEvictionContext(
    )
{
    // Nothing.
}

KReadCache::RegisterForEvictionContext::RegisterForEvictionContext(
    )
{
    Initialize();
}

void
KReadCache::RegisterForEvictionContext::Initialize(
    )
{
    _ReadCache = NULL;
    std::memset(&_FileId, 0, sizeof(_FileId));
    _FileOffset = 0;
    _Item = NULL;
}

void
KReadCache::RegisterForEvictionContext::InitializeForRegister(
    /* [in][out] */ KReadCache& ReadCache,
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset
    )
{
    _ReadCache = &ReadCache;
    _FileId = FileId;
    _FileOffset = FileOffset;
    _Item = NULL;
}

void
KReadCache::RegisterForEvictionContext::OnStart(
    )
{
    CacheItem searchKey(_FileId, _FileOffset, 1);
    CacheItem* item;
    std::uint32_t i;

    _ReadCache->_SpinLock.lock();

    item = _ReadCache->_RangeSorted.Lookup(searchKey);

    if (!item) {

        //
        // The item to register for eviction with was not found.  Simply return that the item is actually already evicted.
        //

        _ReadCache->_SpinLock.unlock();

        Complete(ktl::status::success);

        return;
    }

    //
    // Insert the eviction context into the item.
    //

    _Item = item;

    item->_EvictionNotificationList.AppendTail(this);
    AddRef();

    //
    // Additionally, anything that is 'registered' is automatically to be considered 'non-burst'.  Therefore update the
    // touch table so that it has this timestamp over the entire K range.
    //

    for (i = 0; i < LruKValue; i++) {
       item->UpdateHistory(true);
    }

    _ReadCache->_SpinLock.unlock();
}

void
KReadCache::RegisterForEvictionContext::OnCancel(
    )
{
    bool b;

    _ReadCache->_SpinLock.lock();

    if (_Item) {
        _Item->_EvictionNotificationList.Remove(this);
        Release();
    }

    _ReadCache->_SpinLock.unlock();

    b = Complete(ktl::status::cancelled);

    KTraceCancelCalled(this, true, b, 0);
}

void
KReadCache::RegisterForEvictionContext::OnReuse(
    )
{
    _ReadCache = NULL;
}

KReadCache::CacheItem::~CacheItem(
    )
{
    RegisterForEvictionContext* context;

    //
    // Complete all those that are registered for the eviction of this item.
    //

    while (_EvictionNotificationList.Count()) {
        context = _EvictionNotificationList.RemoveHead();
        KFatal(!context->_Item);
        context->Complete(ktl::status::success);
        context->Release();
    }
}

KReadCache::CacheItem::CacheItem(
    /* [in] */ KReadCache& ReadCache,
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ KIoBufferElement& IoBufferElement
    ) : _EvictionNotificationList(FIELD_OFFSET(RegisterForEvictionContext, RegisterForEvictionListEntry))
{
    Initialize(ReadCache, FileId, FileOffset, IoBufferElement);
}

KReadCache::CacheItem::CacheItem(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ std::uint64_t Length
    ) : _EvictionNotificationList(FIELD_OFFSET(RegisterForEvictionContext, RegisterForEvictionListEntry))
{
    Initialize(FileId, FileOffset, Length);
}

void
KReadCache::CacheItem::UpdateHistory(
    /* [in] */ bool BypassCorrelatedReferenceCheck
    )

/*++

Routine Description:

    This routine updates the history on this cache item with a new touch time.

Arguments:

    None.

Return Value:

    None.

--*/

{
    std::uint64_t s;

    auto const now = std::chrono::steady_clock::now();

    if (!BypassCorrelatedReferenceCheck && now - _LastTouch < _ReadCache->_CorrelatedReferenceTimeout) {

        //
        // This is a correlated reference.  No touch counted for this.
        //

        return;
    }

    //
    // Count this as a new touch.
    //

    _LastTouch = now;
    s = ++(_ReadCache->_CurrentSequenceNumber);
    _TouchHistory[_NextTouchIndex] = s;
    _NextTouchIndex = (_NextTouchIndex  + 1)%LruKValue;
}

void
KReadCache::CacheItem::Insert(
    )

/*++

Routine Description:

    This routine will insert this item into the cache.

Arguments:

    None.

Return Value:

    None.

--*/

{
    bool b;

    //
    // Mark a touch, remembering the current sequence number for this access.
    //

    UpdateHistory();

    //
    // Record the change to the used amount of memory.
    //

    _ReadCache->_CurrentBurstCacheSize += _Length;
    _ReadCache->_CurrentCacheSize += _Length;

    //
    // Add this cache item to the burst LRU and also to the Range Sorted Table.
    //

    _InLru = true;
    _ReadCache->_LruList.InsertHead(this);

    b = _ReadCache->_RangeSorted.Insert(*this);
    KFatal(b);
}

void
KReadCache::CacheItem::Remove(
    )

/*++

Routine Description:

    This routine takes out this cache item from the range table and the LRU list or the LRU-k table.

Arguments:

    None.

Return Value:

    None.

--*/

{
    RegisterForEvictionContext* context;

    //
    // Take the item out of the burst or long term cache, whereever it is.
    //

    if (_InLru) {

        _ReadCache->_LruList.Remove(this);

        KFatal(_Length <= _ReadCache->_CurrentBurstCacheSize);
        KFatal(_Length <= _ReadCache->_CurrentCacheSize);

        _ReadCache->_CurrentBurstCacheSize -= _Length;
        _ReadCache->_CurrentCacheSize -= _Length;

    } else {

        _ReadCache->_LruKSorted.Remove(*this);

        KFatal(_Length <= _ReadCache->_CurrentCacheSize);

        _ReadCache->_CurrentCacheSize -= _Length;
    }

    //
    // Take the item out of the search table.
    //

    _ReadCache->_RangeSorted.Remove(*this);

    //
    // Make 'touch' impossible at this point.
    //

    for (context = _EvictionNotificationList.PeekHead(); context; context = _EvictionNotificationList.Successor(context)) {
        context->_Item = NULL;
    }

}

void
KReadCache::CacheItem::Touch(
    )

/*++

Routine Description:

    This routine records a touch on the given cache item.

Arguments:

    None.

Return Value:

    None.

--*/

{
    //
    // Record this touch in the history.
    //

    UpdateHistory();

    //
    // Take this out of its current cache location.
    //

    if (_InLru) {

        //
        // Just put this item at the MRU end of the LRU list.
        //

        _ReadCache->_LruList.Remove(this);
        _ReadCache->_LruList.InsertHead(this);

        return;
    }

    //
    // Take this out of the LRU-k part of the cache and place it in the LRU part of the cache.
    //

    _ReadCache->_LruKSorted.Remove(*this);

    _InLru = true;
    _ReadCache->_LruList.InsertHead(this);

    //
    // Adjust the amount of burst cache being used accordingly.
    //

    _ReadCache->_CurrentBurstCacheSize += _Length;
}

std::int32_t
KReadCache::CacheItem::RangeCompare(
    /* [in] */ CacheItem& First,
    /* [in] */ CacheItem& Second
    )

/*++

Routine Description:

    This routine compares the ranges of 2 cache items, returning that they are equal if they overlap, or otherwise returning
    which one is in front of the other.

Arguments:

    First   - Supplies the first cache item.

    Second  - Supplies the second cache item.

Return Value:

    <0  - The first cache item's range comes before the second cache item's range.

    0   - The 2 cache item ranges overlap.

    >0  - The first cache item's ranges comes after the second cache item's range.

--*/

{
    std::int32_t r;

    //
    // Compare the GUIDs first.
    //

    r = memcmp(&First._FileId, &Second._FileId, sizeof(opensf::guid));

    if (r) {
        return r;
    }

    //
    // Compare the ranges.
    //

    if (First._FileOffset + First._Length <= Second._FileOffset) {
        return -1;
    }

    if (Second._FileOffset + Second._Length <= First._FileOffset) {
        return 1;
    }

    return 0;
}

std::int32_t
KReadCache::CacheItem::LruKCompare(
    /* [in] */ CacheItem& First,
    /* [in] */ CacheItem& Second
    )

/*++

Routine Description:

    This routine compares the k-th penultimate touches of the given cache items.

Arguments:

    First   - Supplies the first cache item.

    Second  - Supplies the second cache item.

Return Value:

    <0  - The first cache item is less important than the second cache item.

    0   - The 2 cache items are the same.

    >0  - The first cache item is more important than the second cache item.

--*/

{
    std::uint64_t f = First._TouchHistory[First._NextTouchIndex];
    std::uint64_t s = Second._TouchHistory[Second._NextTouchIndex];

    if (f < s) {
        return -1;
    }

    if (f > s) {
        return 1;
    }

    return 0;
}

void
KReadCache::CacheItem::Initialize(
    /* [in] */ KReadCache& ReadCache,
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ KIoBufferElement& IoBufferElement
    )
{
    std::uint32_t i;

    _ReadCache = &ReadCache;
    _FileId = FileId;
    _FileOffset = FileOffset;
    _Length = IoBufferElement.QuerySize();
    _IoBufferElement = &IoBufferElement;

    for (i = 0; i < LruKValue; i++) {
        _TouchHistory[i] = 0;
    }

    _NextTouchIndex = 0;
    _InLru = false;
}

void
KReadCache::CacheItem::Initialize(
    /* [in] */ const opensf::guid& FileId,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ std::uint64_t Length
    )
{
    std::uint32_t i;

    _ReadCache = NULL;
    _FileId = FileId;
    _FileOffset = FileOffset;
    _Length = Length;

    for (i = 0; i < LruKValue; i++) {
        _TouchHistory[i] = 0;
    }

    _NextTouchIndex = 0;
    _InLru = false;
}
