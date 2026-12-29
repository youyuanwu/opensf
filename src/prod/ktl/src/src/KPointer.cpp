/*++

    (c) 2014 by Microsoft Corp. All Rights Reserved.

    KPointer.cpp

    Description:
      Kernel Template Library (KTL): Various Pointer Support Implementations

--*/

#include <algorithm>
#include "ktl.h"

void KSPtrBrokerBase::Store(KSharedBase* object, std::int32_t blockSize, bool transfer)
{
    static_assert(std::atomic<Batch>::is_always_lock_free);
    Batch next{};
    if (object)
    {
        // A moved pointer contributes one reference to the published batch.
        std::uint32_t const count = std::max<std::int32_t>(blockSize, 2);
        object->AddRefs(count - (transfer ? 1 : 0));
        next = {count, object};
    }

    auto previous = _Current.exchange(next);
    if (previous.object)
    {
        previous.object->ReleaseRefs(static_cast<std::uint32_t>(previous.ownedRefs));
    }
}

KSharedBase* KSPtrBrokerBase::Take(std::int32_t blockSize)
{
    auto current = _Current.load();
    while (current.object)
    {
        // One remaining reference marks a refill in progress. A writer can
        // replace the batch even while the refilling reader is paused.
        if (current.ownedRefs == 1)
        {
            current = _Current.load();
            continue;
        }

        Batch remaining{current.ownedRefs - 1, current.object};
        if (!_Current.compare_exchange_weak(current, remaining)) { continue; }

        // Only now does this reader own a reference and may dereference it.
        if (remaining.ownedRefs == 1)
        {
            std::uint32_t const count = std::max<std::int32_t>(blockSize, 2);
            current.object->AddRefs(count);
            Batch refreshed{remaining.ownedRefs + count, current.object};
            if (!_Current.compare_exchange_strong(remaining, refreshed))
            {
                current.object->ReleaseRefs(count);
            }
        }
        return current.object;
    }
    return nullptr;
}

//*** KWeakInterfaceRef implementation
KWeakInterfaceRef::KWeakInterfaceRef() {}
KWeakInterfaceRef::~KWeakInterfaceRef() {}

