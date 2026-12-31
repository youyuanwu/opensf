// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsTypes.h"
#include "StateMachineQueue.h"

import std;

using namespace DNS;

/*static*/
void QueueItem::Create(
    /* [out] */ QueueItem::SPtr& spItem,
    /* [in] */ KAllocator& allocator,
    /* [in] */ SmMessage message
)
{
    spItem = _new(TAG, allocator) QueueItem(message);
    KInvariant(spItem != nullptr);
}

QueueItem::QueueItem(
    /* [in] */ SmMessage msg
) : _msg(msg)
{
}

QueueItem::~QueueItem()
{
}

/*static*/
void StateMachineQueue::Create(
    /* [out] */ StateMachineQueue::SPtr& spQueue,
    /* [in] */ KAllocator& allocator
)
{
    spQueue = _new(TAG, allocator) StateMachineQueue();
    KInvariant(spQueue != nullptr);
}

StateMachineQueue::StateMachineQueue() :
    SmQueue(TAG, FIELD_OFFSET(QueueItem, _links))
{
}

StateMachineQueue::~StateMachineQueue()
{
}

void StateMachineQueue::DeactivateQueue()
{
    if (_IsActive)
    {
        DroppedItemCallback callback(this, &StateMachineQueue::OnDroppedItem);
        SmQueue::Deactivate(callback);
    }
}

bool StateMachineQueue::Enqueue(
    /* [in] */ QueueItem& item,
    /* [in] */ Priority priority
)
{
    bool fResult = false;

    if ((priority != Priority::High) || (_EnqueuedItemLists[priority].Count() == 0))
    {
        item.AddRef();
        if (__super::Enqueue(item, static_cast<std::uint32_t>(priority)) == STATUS_SUCCESS)
        {
            fResult = true;
        }
        else
        {
            item.Release();
        }
    }

    return fResult;
}

void StateMachineQueue::OnDroppedItem(
    /* [in] */ SmQueue& deactivatingQueue,
    /* [in] */ QueueItem& droppedItem
)
{
    static_cast<void>(deactivatingQueue);

    //
    // Undo AddRef that was done by the Enqueue.
    //
    droppedItem.Release();
}
