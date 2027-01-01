/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KAsyncLock.h

    Description:
        Kernel Template Library (KTL): Async Lock Class Definitions

    Notes:
        KAsyncLock can only be used from within the context of a KAsyncContext. See 
        KAsyncContext::AcquireLock() and KAsyncContext::ReleaseLock().

    History:
      richhas          23-Sep-2010         Initial version.
      richhas          19-Oct-2010         Removed KShared<> base.

--*/

#pragma once
#include <mutex>

//** KAsyncLock Definitions
class KAsyncLock 
{
    K_DENY_COPY(KAsyncLock);

public:
    NOFAIL KAsyncLock();
    ~KAsyncLock();

private:
    friend class KAsyncContextBase;
    friend class KAsyncContextTestDerivation;

    bool
    AcquireLock(/* [in] */ KAsyncContextBase* RequesterPtr);

    void
    ReleaseLock(/* [in] */ KAsyncContextBase* RequesterPtr);

    bool
    IsLockOwner(/* [in] */ KAsyncContextBase* RequesterPtr);

    bool
    CancelAcquire(/* [in] */ KAsyncContextBase* RequesterPtr);

private:
    std::mutex                       _ThisLock;
    KSharedPtr<KAsyncContextBase>   _OwnerSPtr;
    LinkListHeader                  _Waiters;
};
