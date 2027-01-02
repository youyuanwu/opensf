module opensf.ktl.core;
import std;

static KtlSystemCoreImp* DefaultKtlSystemCoreImpSingleton = nullptr;

std::mutex KtlSystemCoreImp::gs_SingletonLock;

KtlSystemCore&
KtlSystemCoreImp::GetDefaultKtlSystemCore()
{
    ktl::DebugAssert([&] { return DefaultKtlSystemCoreImpSingleton != nullptr; });
    return *DefaultKtlSystemCoreImpSingleton;
}

KtlSystemCore*
KtlSystemCoreImp::TryGetDefaultKtlSystemCore()
{
    std::lock_guard guard(gs_SingletonLock);
    if (DefaultKtlSystemCoreImpSingleton) { return DefaultKtlSystemCoreImpSingleton; }

    KtlSystemCoreImp* system = nullptr;
    if (!ktl::status::succeeded(Create(system))) { return nullptr; }
    DefaultKtlSystemCoreImpSingleton = system;
    return system;
}

ktl::StatusCode
KtlSystemCoreImp::Create(/* [out] */ KtlSystemCoreImp*& ResultSystem)
{
    ResultSystem = nullptr;
    auto result = new (std::nothrow) KtlSystemCoreImp();
    if (!result) { return ktl::status::insufficient_resources; }
    auto status = result->Status();
    if (!ktl::status::succeeded(status))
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
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_NonPagedAllocator;
}

KAllocator&
KtlSystemCoreImp::PagedAllocator()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_PagedAllocator;
}

KAllocator&
KtlSystemCoreImp::PageAlignedRawAllocator()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_RawPageAlignedAllocator;
}

//** KtlSystemCoreImp Implementation
KtlSystemCoreImp::KtlSystemCoreImp()
{
    _NonPagedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlCoreNonPageAlignedAllocator(nullptr);
    if (_NonPagedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    _PagedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlCoreNonPageAlignedAllocator(nullptr);
    if (_PagedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    _RawPageAlignedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlCorePageAlignedAllocator(nullptr);
    if (_RawPageAlignedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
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
