#include <KtlSystemCoreImp.h>

static KtlSystemCoreImp* DefaultKtlSystemCoreImpSingleton = nullptr;

KSpinLock KtlSystemCoreImp::gs_SingletonLock;

KtlSystemCore&
KtlSystemCoreImp::GetDefaultKtlSystemCore()
{
    KAssert(DefaultKtlSystemCoreImpSingleton != nullptr);
    return *DefaultKtlSystemCoreImpSingleton;
}

KtlSystemCore*
KtlSystemCoreImp::TryGetDefaultKtlSystemCore()
{
    KtlSystemCoreImp* system = nullptr;
    K_LOCK_BLOCK(KtlSystemCoreImp::gs_SingletonLock)
    {
        system = DefaultKtlSystemCoreImpSingleton;
        if (system)
        {
            break;
        }

        NTSTATUS status = KtlSystemCoreImp::Create(system);
        if (!NT_SUCCESS(status))
        {
            system = nullptr;
            break;
        }

        DefaultKtlSystemCoreImpSingleton = system;
    }

    return system;
}

NTSTATUS
KtlSystemCoreImp::Create(__out KtlSystemCoreImp*& ResultSystem)
{
    KtlSystemCoreImp* result = nullptr;
    ResultSystem = nullptr;

    result = (KtlSystemCoreImp*)ExAllocatePoolWithTag(
        GetProcessHeap(),
        NonPagedPool,
        sizeof(KtlSystemCoreImp),
        KTL_TAG_BASE);

    NTSTATUS status;
    if (result == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
    }
    else
    {
        result->KtlSystemCoreImp::KtlSystemCoreImp();
        status = result->Status();
        if (!NT_SUCCESS(status))
        {
            result->KtlSystemCoreImp::~KtlSystemCoreImp();
            ExFreePool(
                GetProcessHeap(),
                result);
            result = nullptr;
        }
        else
        {
            ResultSystem = result;
        }
    }

    return status;
}

KAllocator&
KtlSystemCoreImp::NonPagedAllocator()
{
    KFatal(Status() == STATUS_SUCCESS);
    return *_NonPagedAllocator;
}

KAllocator&
KtlSystemCoreImp::PagedAllocator()
{
    KFatal(Status() == STATUS_SUCCESS);
    return *_PagedAllocator;
}

KAllocator&
KtlSystemCoreImp::PageAlignedRawAllocator()
{
    KFatal(Status() == STATUS_SUCCESS);
    return *_RawPageAlignedAllocator;
}

//** KtlSystemCoreImp Implementation
KtlSystemCoreImp::KtlSystemCoreImp()
{
    _HeapHandle = nullptr;
    //
    // For user mode, create our own heap dedicated to this KtlSystem
    //
    _HeapHandle = HeapCreate(0,          // No Options
                             0,          // start with 1 page
                             0);         // No maximum size

    if (_HeapHandle == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    // Create the allocators
    _NonPagedAllocator = nullptr;
    _PagedAllocator = nullptr;
    _RawPageAlignedAllocator = nullptr;

    // This "first" allocation must be done from an external heap - not using any of the "new"
    // plumbing.
    _SystemHeap = (NonPagedKAllocator*)ExAllocatePoolWithTag(
        _HeapHandle,
        NonPagedPool,
        sizeof(NonPagedKAllocator),
        KTL_TAG_BASE);

    if (_SystemHeap == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }
    _SystemHeap->KtlCoreNonPageAlignedAllocator<NonPagedPool>::KtlCoreNonPageAlignedAllocator(
        _HeapHandle,
        nullptr);    // CTOR

    // Now we can use _SystemHeap for the internal KtlSystemCoreImp state - using the normal
    // "new" plumbing
    _NonPagedAllocator = _new(KTL_TAG_BASE, *_SystemHeap) NonPagedKAllocator(
        _HeapHandle,
        nullptr);
    if (_NonPagedAllocator == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    _PagedAllocator = _new(KTL_TAG_BASE, *_SystemHeap) PagedKAllocator(
        _HeapHandle,
        nullptr);
    if (_PagedAllocator == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    _RawPageAlignedAllocator = _new(KTL_TAG_BASE, *_SystemHeap) KtlCorePageAlignedAllocator(nullptr);
    if (_RawPageAlignedAllocator == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }
}

KtlSystemCoreImp::~KtlSystemCoreImp()
{
    // dtor the allocators
    if (_RawPageAlignedAllocator != nullptr)
    {
        _delete(_RawPageAlignedAllocator);
        _RawPageAlignedAllocator = nullptr;
    }
    if (_PagedAllocator != nullptr)
    {
        _delete(_PagedAllocator);
        _PagedAllocator = nullptr;
    }
    if (_NonPagedAllocator != nullptr)
    {
        _delete(_NonPagedAllocator);
        _NonPagedAllocator = nullptr;
    }

    // Do last
    if (_SystemHeap != nullptr)
    {
        _SystemHeap->~KtlCoreNonPageAlignedAllocator();
        ExFreePool(_HeapHandle, _SystemHeap);
        _SystemHeap = nullptr;
    }

    if (_HeapHandle != nullptr)
    {
        HeapDestroy(_HeapHandle);
        _HeapHandle = nullptr;
    }
}

    void 
    KtlSystemCoreImp::SetEnableAllocationCounters(bool ToEnabled)
    {
        _PagedAllocator->SetEnableAllocationCounters(ToEnabled);
        _NonPagedAllocator->SetEnableAllocationCounters(ToEnabled);
    }
