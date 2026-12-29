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
    QueueItem::SPtr& spItem,
    KAllocator& allocator,
    SmMessage message
)
{
    spItem = _new(TAG, allocator) QueueItem(message);
    KInvariant(spItem != nullptr);
}

QueueItem::QueueItem(
    SmMessage msg
) : _msg(msg)
{
}

QueueItem::~QueueItem()
{
}

/*static*/
void StateMachineQueue::Create(
    StateMachineQueue::SPtr& spQueue,
    KAllocator& allocator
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
    QueueItem& item,
    Priority priority
)
{
    bool fResult = false;

    if ((priority != Priority::High) || (_EnqueuedItemLists[priority].Count() == 0))
    {
        item.AddRef();
        if (__super::Enqueue(item, static_cast<ULONG>(priority)) == STATUS_SUCCESS)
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
    SmQueue& deactivatingQueue,
    QueueItem& droppedItem
)
{
    static_cast<void>(deactivatingQueue);

    //
    // Undo AddRef that was done by the Enqueue.
    //
    droppedItem.Release();
}
