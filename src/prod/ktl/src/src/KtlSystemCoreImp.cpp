#include <KtlSystemCoreImp.h>

static KtlSystemCoreImp* DefaultKtlSystemCoreImpSingleton = nullptr;

std::mutex KtlSystemCoreImp::gs_SingletonLock;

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
    ResultSystem = nullptr;
    auto result = new (std::nothrow) KtlSystemCoreImp();
    if (!result) { return STATUS_INSUFFICIENT_RESOURCES; }
    auto status = result->Status();
    if (!NT_SUCCESS(status))
    {
        delete result;
    }
    else
    {
        ResultSystem = result;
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
    _NonPagedAllocator = _new(KTL_TAG_BASE, _SystemHeap) KtlCoreNonPageAlignedAllocator(nullptr);
    if (_NonPagedAllocator == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    _PagedAllocator = _new(KTL_TAG_BASE, _SystemHeap) KtlCoreNonPageAlignedAllocator(nullptr);
    if (_PagedAllocator == nullptr)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    _RawPageAlignedAllocator = _new(KTL_TAG_BASE, _SystemHeap) KtlCorePageAlignedAllocator(nullptr);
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
}

void KtlSystemCoreImp::SetEnableAllocationCounters(bool ToEnabled)
{
    _PagedAllocator->SetEnableAllocationCounters(ToEnabled);
    _NonPagedAllocator->SetEnableAllocationCounters(ToEnabled);
}
