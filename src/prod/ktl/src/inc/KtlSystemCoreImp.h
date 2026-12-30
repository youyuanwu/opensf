/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    KtlSystemCoreImp.h

    Description:
        Types and definition published by the KtlSystemCoreImp class

--*/

#pragma once
#include <mutex>

#include <ktl.h>

//* KtlSystemCoreImp
class KtlSystemCoreImp : public KtlSystemCore
{
public:
    static KtlSystemCore&
    GetDefaultKtlSystemCore();

    static KtlSystemCore*
    TryGetDefaultKtlSystemCore();

    KAllocator&
    NonPagedAllocator() override;

    KAllocator&
    PagedAllocator() override;

    KAllocator&
    PageAlignedRawAllocator() override;

        void SetEnableAllocationCounters(bool ToEnabled) override;

protected:

    KtlCoreNonPageAlignedAllocator  _SystemHeap{nullptr};
    KtlCoreNonPageAlignedAllocator* _NonPagedAllocator = nullptr;
    KtlCoreNonPageAlignedAllocator* _PagedAllocator = nullptr;
    KtlCorePageAlignedAllocator*    _RawPageAlignedAllocator = nullptr;

    static std::mutex             gs_SingletonLock;

    static ktl::StatusCode
    Create(/* [out] */ KtlSystemCoreImp*& ResultSystem);

    KtlSystemCoreImp();
    virtual ~KtlSystemCoreImp();
};

