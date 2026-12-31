// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

namespace DNS
{
    using ::_delete;

    enum Priority
    {
        High = 0,
        Normal,
        Count
    };

    enum SmMessage : std::uint32_t
    {
        SmMsgSuccess = 1,
        SmMsgFailure,
        SmMsgTerminate
    };

    class QueueItem :
        public KShared<QueueItem>
    {
        K_FORCE_SHARED(QueueItem);

    public:
        static void Create(
            /* [out] */ QueueItem::SPtr& spItem,
            /* [in] */ KAllocator& allocator,
            /* [in] */ SmMessage message
        );

    private:
        QueueItem(
            /* [in] */ SmMessage msg
        );

    public:
        KListEntry _links;
        SmMessage  _msg;
    };

    typedef KAsyncQueue<QueueItem, Priority::Count> SmQueue;

    class StateMachineQueue : public SmQueue
    {
        K_FORCE_SHARED_WITH_INHERITANCE(StateMachineQueue);

    private:
        //
        // Hide some of KAsyncQueue's public interface
        //
        using KAsyncQueue::Create;
        using KAsyncQueue::Enqueue;
        using KAsyncQueue::Deactivate;

    public:
        static void Create(
            /* [out] */ StateMachineQueue::SPtr& spQueue,
            /* [in] */ KAllocator& allocator
        );

        void DeactivateQueue();

        virtual bool Enqueue(
            /* [in] */ QueueItem& message,
            /* [in] */ Priority priority
        );

    private:
        void OnDroppedItem(
            /* [in] */ SmQueue& deactivatingQueue,
            /* [in] */ QueueItem& droppedItem
        );
    };
}
