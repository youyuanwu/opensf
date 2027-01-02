/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KtlSystemBase.cpp

    Description:
      Kernel Tempate Library (KTL) system instance base class

      Implements the common aspects of the KtlSystem abstraction and provides
      a base class so that application specific derivation are easy to build.

    History:
      richhas          14-July-2011         Initial version.

--*/

module;
#include <cstddef>

module opensf.ktl.runtime;
import std;
import opensf.ktl.trace;

extern "C++" {
KtlSysBaseNonPageAlignedAllocator::~KtlSysBaseNonPageAlignedAllocator()
{
    if (GetKtlSystem().GetStrictAllocationChecks())
    {
        ktl::Invariant(GetAllocsRemaining() == 0, "GetAllocsRemaining() == 0");
    }
}

//** KtlSysBasePageAlignedAllocator
KtlSysBasePageAlignedAllocator::KtlSysBasePageAlignedAllocator(KtlSystemBase* const System)
    :   KtlCorePageAlignedAllocator(System)
{
}

KtlSysBasePageAlignedAllocator::~KtlSysBasePageAlignedAllocator()
{
    if (GetKtlSystem().GetStrictAllocationChecks())
    {
        ktl::Invariant(_AllocationCount == 0, "_AllocationCount == 0");
    }
}

//** KtlSystemBase Implementation
std::atomic<std::int32_t> KtlSystemBase::CountOfSystemInstances{0};

KtlSystemBase::KtlSystemBase(const opensf::guid& InstanceId, std::uint32_t ThreadPoolThreadLimit)
    :   _InstanceId(InstanceId),
        _ObjectCompare(&ObjectEntryKey::Compare),
        _ObjectTable(offsetof(ObjectEntryKey, TableEntry), _ObjectCompare)
{
    ++CountOfSystemInstances;

    _IsActive = false;
    _AllocationChecksOn = true;
    _IsSystemThreadPoolDefault = true;

    _NonPagedThreadPoolAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlSysBaseNonPageAlignedAllocator(this);
    if (_NonPagedThreadPoolAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    _NonPagedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlSysBaseNonPageAlignedAllocator(this);
    if (_NonPagedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    _PagedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlSysBaseNonPageAlignedAllocator(this);
    if (_PagedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    _RawPageAlignedAllocator = new (KTL_TAG_BASE, _SystemHeap) KtlSysBasePageAlignedAllocator(this);
    if (_RawPageAlignedAllocator == nullptr)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    // Allocate the thread pools for the system
    auto status = KThreadPool::Create(_ThreadPool, *_NonPagedThreadPoolAllocator, KTL_TAG_BASE, ThreadPoolThreadLimit);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    KThreadPool::CreateSystem(_SystemThreadPool, *_NonPagedThreadPoolAllocator, KTL_TAG_BASE);
    if (!_SystemThreadPool)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }

    // Keep global list of KtlSyetmBase instances for debug support
    {
        std::lock_guard guard(gs_GlobalLock);
        KNodeList<KtlSystemBase>&   systemsList = *UnsafeGetKtlSystemBases();
        systemsList.AppendTail(this, &KtlSystemBase::_KtlSystemsListEntry);
    }
}

KtlSystemBase::~KtlSystemBase()
{
    ktl::Invariant(!_IsActive, "!_IsActive");

    // ThreadPools should destruct if they were ctor'd
    if (_SystemThreadPool)
    {
        ktl::Invariant(_SystemThreadPool.Reset(), "_SystemThreadPool.Reset()");
    }
    if (_ThreadPool)
    {
        ktl::Invariant(_ThreadPool.Reset(), "_ThreadPool.Reset()");
    }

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
    if (_NonPagedThreadPoolAllocator != nullptr)
    {
        _delete(_NonPagedThreadPoolAllocator);
        _NonPagedThreadPoolAllocator = nullptr;
    }

    // drop this instance from global list of KtlSystemBase instances
    {
        std::lock_guard guard(gs_GlobalLock);
        KNodeList<KtlSystemBase>&   systemsList = *UnsafeGetKtlSystemBases();
        if (_KtlSystemsListEntry.Flink) { systemsList.Remove(this); }
    }

    --CountOfSystemInstances;
}

void KtlSystemBase::SetEnableAllocationCounters(bool ToEnabled)
{
    _PagedAllocator->SetEnableAllocationCounters(ToEnabled);
    _NonPagedAllocator->SetEnableAllocationCounters(ToEnabled);
}


void
KtlSystemBase::Activate(/* [in] */ std::uint32_t MaxActiveDurationInMsecs)
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::Invariant(!_IsActive, "!_IsActive");
        _IsActive = true;
    }

    // Inform the derivation that it is time to start it's internal services; it only returns success when
    // it has reached a safe point where the started system is functional.
    ktl::StatusCode        status = StartSystemInstance(MaxActiveDurationInMsecs);
    SetStatus(status);
}

void
KtlSystemBase::Deactivate(/* [in] */ std::uint32_t MaxDeactiveDurationInMsecs)
{
        ktl::Invariant(!IsCurrentThreadOwned(), "!IsCurrentThreadOwned()");        // NOTE: Deactivate() can't be called on a KTL thread - will deadlock/fail

    {
        std::lock_guard guard(_ThisLock);
        ktl::Invariant(_IsActive, "_IsActive");
        _IsActive = false;
    }

    // Tell the derivation to start its shutdown process
    ktl::StatusCode        status = StartSystemInstanceShutdown();
    if (!ktl::status::succeeded(status))
    {
        SetStatus(status);
        return;
    }

    //
    // Clean up the object table.
    //

    while (_ObjectTable.Count()) {
        ObjectEntry* p = _ObjectTable.First();
        _ObjectTable.Remove(*p);
        _delete(p);
    }

    if (_AllocationChecksOn)
    {
        // Wait for our allocators(heaps) to drain - or MaxDeactiveDurationInMsecs
        using namespace std::chrono;
        auto const deadline = MaxDeactiveDurationInMsecs == KtlSystem::InfiniteTime
            ? steady_clock::time_point::max()
            : steady_clock::now() + milliseconds(MaxDeactiveDurationInMsecs);

        KEvent          heapEmptyEvent(false, false);
        ktl::Invariant(ktl::status::succeeded(heapEmptyEvent.Status()),
            "ktl::status::succeeded(heapEmptyEvent.Status())");
        auto waitForEmpty = [&] {
            return steady_clock::now() < deadline && heapEmptyEvent.WaitUntil(deadline);
        };

        _RawPageAlignedAllocator->SignalWhenEmpty(heapEmptyEvent);
        if (!waitForEmpty())
        {
            // Timeout
            _RawPageAlignedAllocator->ClearHeapEmptyEvent();
            TimeoutDuringDeactivation();
            SetStatus(ktl::status::unsuccessful);
            return;
        }

        _PagedAllocator->SignalWhenEmpty(heapEmptyEvent);
        if (!waitForEmpty())
        {
            // Timeout
            _PagedAllocator->ClearHeapEmptyEvent();
            TimeoutDuringDeactivation();
            SetStatus(ktl::status::unsuccessful);
            return;
        }

        _NonPagedAllocator->SignalWhenEmpty(heapEmptyEvent);
        if (!waitForEmpty())
        {
            // Timeout
            _NonPagedAllocator->ClearHeapEmptyEvent();
            TimeoutDuringDeactivation();
            SetStatus(ktl::status::unsuccessful);
            return;
        }

        // At this point there are no application items in any of the heaps - release the thread pools.
        // The thread pools' shutdown will be detected because the _NonPagedThreadPoolAllocator
        // allocator will go empty.
        _SystemThreadPool.Reset();
        _ThreadPool.Reset();

        _NonPagedThreadPoolAllocator->SignalWhenEmpty(heapEmptyEvent);
        if (!waitForEmpty())
        {
            // Timeout
            _NonPagedThreadPoolAllocator->ClearHeapEmptyEvent();
            TimeoutDuringDeactivation();
            SetStatus(ktl::status::unsuccessful);
            return;
        }

        // Next delete all allocators. This should allow the _SystemHeap to drain.
        _delete(_RawPageAlignedAllocator);
        _RawPageAlignedAllocator = nullptr;

        _delete(_PagedAllocator);
        _PagedAllocator = nullptr;

        _delete(_NonPagedAllocator);
        _NonPagedAllocator = nullptr;

        _delete(_NonPagedThreadPoolAllocator);
        _NonPagedThreadPoolAllocator = nullptr;

        // The system heap is hidden and thus should be empty
        _SystemHeap.SignalWhenEmpty(heapEmptyEvent);
        ktl::Invariant(waitForEmpty(), "waitForEmpty()");
    }
}

opensf::guid
KtlSystemBase::GetInstanceId()
{
    return _InstanceId;
}

KAllocator&
KtlSystemBase::NonPagedAllocator()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_NonPagedAllocator;
}

KAllocator&
KtlSystemBase::PagedAllocator()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_PagedAllocator;
}

KAllocator&
KtlSystemBase::PageAlignedRawAllocator()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_RawPageAlignedAllocator;
}

KThreadPool&
KtlSystemBase::DefaultThreadPool()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_ThreadPool.RawPtr();
}

KThreadPool&
KtlSystemBase::DefaultSystemThreadPool()
{
    ktl::Invariant(Status() == ktl::status::success, "Status() == ktl::status::success");
    return *_SystemThreadPool.RawPtr();
}

ktl::StatusCode
KtlSystemBase::RegisterGlobalObject(
    /* [in][string] */ const wchar_t* ObjectName,
    /* [in][out] */ KSharedBase& Object
    )
{
    ObjectEntry* objectEntry;
    ktl::StatusCode status;
    bool b = false;

    objectEntry = new (KTL_TAG_BASE, NonPagedAllocator()) ObjectEntry(NonPagedAllocator());

    if (!objectEntry)
    {
        return ktl::status::insufficient_resources;
    }

    objectEntry->ObjectName = ObjectName;

    status = objectEntry->ObjectName.Status();

    if (!ktl::status::succeeded(status))
    {
        _delete(objectEntry);
        return status;
    }

    objectEntry->Object = &Object;
    objectEntry->String = objectEntry->ObjectName;

    {
        std::lock_guard guard(_ThisLock);
        b = _ObjectTable.Insert(*objectEntry);
    }

    if (!b)
    {
        _delete(objectEntry);
        return ktl::status::object_name_collision;
    }

    return ktl::status::success;
}

void
KtlSystemBase::UnregisterGlobalObject(
    /* [in][string] */ const wchar_t* ObjectName
    )
{
    ObjectEntry* p = nullptr;
    ObjectEntryKey key;

    key.String = ObjectName;

    {
        std::lock_guard guard(_ThisLock);
        p = _ObjectTable.Lookup(key);

        if (p)
        {
            _ObjectTable.Remove(*p);
        }
    }

    if (p)
    {
        _delete(p);
    }
}

KSharedBase::SPtr
KtlSystemBase::GetGlobalObjectSharedBase(
    /* [in][string] */ const wchar_t* ObjectName
    )
{
    ObjectEntry* p = nullptr;
    ObjectEntryKey key;
    KSharedBase::SPtr object;

    key.String = ObjectName;

    {
        std::lock_guard guard(_ThisLock);
        p = _ObjectTable.Lookup(key);

        if (!p)
        {
            return nullptr;
        }

        object = p->Object;
    }

    return object;
}

void
KtlSystemBase::SetStrictAllocationChecks(bool AllocationChecksOn)
{
    _AllocationChecksOn = AllocationChecksOn;
}

bool
KtlSystemBase::GetStrictAllocationChecks()
{
    return _AllocationChecksOn;
}

void
KtlSystemBase::SetDefaultSystemThreadPoolUsage(bool OnOrOff)
{
    _IsSystemThreadPoolDefault = OnOrOff;
}

bool
KtlSystemBase::GetDefaultSystemThreadPoolUsage()
{
    return _IsSystemThreadPoolDefault;
}

// Debug support
void
KtlSystemBase::DumpDebugInfo()
{
    std::uint8_t           asciiIdStr[SizeOfAsciiGUIDStr];
    DumpDebugInstanceId(&asciiIdStr[0]);
    struct Boolean
    {
        static std::uint8_t
        ToUCHAR(bool Value)
        {
            return Value ? 'T' : 'F';
        }
    };

    KDbgPrintf("KtlSystemBase::DumpDebugInfo: Instance@: 0x%016llX: Id: %s; Status(): 0x%08X; "
               "_IsActive: %c; _AllocationChecksOn: %c\n",
        static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(this)),
        reinterpret_cast<const char*>(asciiIdStr),
        static_cast<unsigned>(Status()),
        Boolean::ToUCHAR(_IsActive),
        Boolean::ToUCHAR(_AllocationChecksOn));

    struct AllocatorDesc
    {
        const char*       _Description;
        KtlCoreAllocator* _Allocator;

        AllocatorDesc(/* [in] */ const char* Description, /* [in] */ KtlCoreAllocator* Allocator)
            :   _Description(Description),
                _Allocator(Allocator)
        {
        }
    };

    AllocatorDesc           allocatorDescs[] =
    {
        AllocatorDesc("_SystemHeap", &_SystemHeap),
        AllocatorDesc("_NonPagedThreadPoolAllocator", _NonPagedThreadPoolAllocator),
        AllocatorDesc("_NonPagedAllocator", _NonPagedAllocator),
        AllocatorDesc("_PagedAllocator", _PagedAllocator),
        AllocatorDesc("_RawPageAlignedAllocator", _RawPageAlignedAllocator),
        AllocatorDesc(nullptr, nullptr)
    };

    AllocatorDesc*          ad = &allocatorDescs[0];
    while (ad->_Allocator != nullptr)
    {
        KDbgPrintf("\t%s@:  0x%016llX: Allocations: %llu; _IsLocked: %c\n",
            ad->_Description,
            static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(ad->_Allocator)),
            static_cast<unsigned long long>(ad->_Allocator->GetAllocsRemaining()),
            Boolean::ToUCHAR(ad->_Allocator->GetIsLocked()));

        ad->_Allocator->DebugDump();
        ad++;
    }

    DumpSystemInstanceDebugInfo();
}

void
KtlSystemBase::DumpDebugInstanceId(std::uint8_t* Result)
{
    struct HexPair
    {
        static void
        ToAscii(std::uint8_t Value, std::uint8_t* OutputPtr)
        {
            static std::uint8_t        printableChars[] = "0123456789ABCDEF";

            OutputPtr[0] = printableChars[((Value & 0xF0) >> 4)];
            OutputPtr[1] = printableChars[(Value & 0x0F)];
        }
    };

    Result[0] = '{';

    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data1 >> 24), &Result[1+0]);
    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data1 >> 16), &Result[1+2]);
    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data1 >> 8), &Result[1+4]);
    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data1 >> 0), &Result[1+6]);
    Result[1+8] = '-';

    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data2 >> 8), &Result[10+0]);
    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data2 >> 0), &Result[10+2]);
    Result[10+4] = '-';

    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data3 >> 8), &Result[15+0]);
    HexPair::ToAscii((std::uint8_t)(_InstanceId.Data3 >> 0), &Result[15+2]);
    Result[15+4] = '-';

    HexPair::ToAscii(_InstanceId.Data4[0], &Result[20+0]);
    HexPair::ToAscii(_InstanceId.Data4[1], &Result[20+2]);
    Result[20+4] = '-';

    HexPair::ToAscii(_InstanceId.Data4[2], &Result[25+0]);
    HexPair::ToAscii(_InstanceId.Data4[3], &Result[25+2]);
    HexPair::ToAscii(_InstanceId.Data4[4], &Result[25+4]);
    HexPair::ToAscii(_InstanceId.Data4[5], &Result[25+6]);
    HexPair::ToAscii(_InstanceId.Data4[6], &Result[25+8]);
    HexPair::ToAscii(_InstanceId.Data4[7], &Result[25+10]);

    Result[25+12] = '}';
    Result[25+13] = 0;
}

// Default derivation implementation
ktl::StatusCode
KtlSystemBase::StartSystemInstance(/* [in] */ std::uint32_t MaxActiveDurationInMsecs)
{
    static_cast<void>(MaxActiveDurationInMsecs);
    return ktl::status::success;
}

ktl::StatusCode
KtlSystemBase::StartSystemInstanceShutdown()
{
    return ktl::status::success;
}

void
KtlSystemBase::DumpSystemInstanceDebugInfo()
{
}

void
KtlSystemBase::TimeoutDuringDeactivation()
{
    DebugOutputKtlSystemBases();
    ktl::Invariant(false, "false");
}




//* Global KtlSystemBase implementation

ktl::TrackedMutex    KtlSystemBase::gs_GlobalLock;


// Keep the debugger-visible list alive through process teardown.
alignas(KNodeList<KtlSystemBase>) std::uint8_t KtlSystemListStorage[sizeof(KNodeList<KtlSystemBase>)];

KNodeList<KtlSystemBase>*
KtlSystemBase::UnsafeGetKtlSystemBases()
{
    ktl::DebugAssert([&] { return gs_GlobalLock.owned_by_current_thread(); });

    static auto* const result = new (KtlSystemListStorage) KNodeList<KtlSystemBase>();
    return result;
}

KNodeList<KtlSystemBase>&
KtlSystemBase::GetKtlSystemBases()
{
    KNodeList<KtlSystemBase>*   result = nullptr;

    {
        std::lock_guard guard(gs_GlobalLock);
        result = UnsafeGetKtlSystemBases();
    }

    return *result;
}

KtlSystemBase* KtlSystemBase::TryFindKtlSystem(/* [in] */ opensf::guid& ForId)
{
    {
        std::lock_guard guard(gs_GlobalLock);
        KNodeList<KtlSystemBase>&   systemsList = *UnsafeGetKtlSystemBases();
        KtlSystemBase*              nextSystem = systemsList.PeekHead();

        while (nextSystem != nullptr)
        {
            if (nextSystem->GetInstanceId() == ForId)
            {
                return nextSystem;
            }
            nextSystem = systemsList.Successor(nextSystem);
        }
    }

    return nullptr;
}

void
KtlSystemBase::DebugOutputKtlSystemBases()
{
    {
        std::lock_guard guard(gs_GlobalLock);
        KNodeList<KtlSystemBase>&   systemsList = *UnsafeGetKtlSystemBases();
        KtlSystemBase*              nextSystem = systemsList.PeekHead();

        KDbgPrintf("KtlSystemBase::DebugOutputKtlSystemBases(): %u Systems...\n", systemsList.Count());

        while (nextSystem != nullptr)
        {
            nextSystem->DumpDebugInfo();
            nextSystem = systemsList.Successor(nextSystem);
        }
    }
}

std::int32_t
KtlSystemBase::ObjectEntryKey::Compare(
    /* [in] */ ObjectEntryKey& First,
    /* [in] */ ObjectEntryKey& Second
    )
{
    return std::wcscmp(First.String, Second.String);
}

//* KtlSystem imp
KtlSystem::KtlSystem()
{
}

KtlSystem::~KtlSystem()
{
}

KAllocator&
KtlSystem::GlobalNonPagedAllocator()
{
    return GetDefaultKtlSystem().NonPagedAllocator();
}

KAllocator&
KtlSystem::GlobalPagedAllocator()
{
    return GetDefaultKtlSystem().PagedAllocator();
}

bool
KtlSystem::IsCurrentThreadOwned()
{
	{
		std::lock_guard guard(KtlSystemBase::gs_GlobalLock);
		KNodeList<KtlSystemBase>&   systemsList = *KtlSystemBase::UnsafeGetKtlSystemBases();
		KtlSystemBase*              nextSystem = systemsList.PeekHead();

		while (nextSystem != nullptr)
		{
			if (nextSystem->_IsActive)
			{
				KThreadPool::SPtr	tp = &nextSystem->DefaultThreadPool();

				if (tp)
				{
					ktl::Invariant(tp->IsCurrentThreadOwnedSupported(), "tp->IsCurrentThreadOwnedSupported()");
					if (tp->IsCurrentThreadOwned())
					{
						return true;
					}
				}

				tp = &nextSystem->DefaultSystemThreadPool();
				if (tp)
				{
					ktl::Invariant(tp->IsCurrentThreadOwnedSupported(), "tp->IsCurrentThreadOwnedSupported()");
					if (tp->IsCurrentThreadOwned())
					{
						return true;
					}
				}
			}
			nextSystem = systemsList.Successor(nextSystem);
		}
	}

	return false;
}

//
// KtlSystemChildCleanup methods
//

KtlSystemChildCleanup::KtlSystemChildCleanup(
    /* [in] */ KtlSystem& ParentKtlSystem
    ) : _ParentKtlSystem(ParentKtlSystem), _ChildKtlSystem(nullptr)
{
}

KtlSystemChildCleanup::~KtlSystemChildCleanup()
{
}

void
KtlSystemChildCleanup::RunCleanup(
    /* [in] */ KtlSystemChild& ChildKtlSystem,
    /* [in] */ std::uint32_t MaxDeactiveDurationInMsecs
    )
{
    //
    // Each KtlSystemChildCleanup should only be attached to one child KTL system.
    // Otherwise we run the risk of leaking the child KTL system.
    //
    auto p = std::atomic_ref(_ChildKtlSystem).exchange(&ChildKtlSystem);
    ktl::DebugAssert([&] { return !p; });
#if !DBG
    static_cast<void>(p);
#endif

    _ChildDeactivateTimeInMsecs = MaxDeactiveDurationInMsecs;

    //
    // Queue this object as a work item to the parent KtlSystem's thread pool.
    //
    _ParentKtlSystem.DefaultSystemThreadPool().QueueWorkItem(*this);
}

void KtlSystemChildCleanup::Execute()
{
    ktl::DebugAssert([&] { return _ChildKtlSystem != nullptr; });

    //
    // Shut down the child KTL system. This call blocks until all resources inside the child KTL system are drained.
    //
    _ChildKtlSystem->Deactivate(_ChildDeactivateTimeInMsecs);

    //
    // Notify the derived class that the child KTL system has been deactivated and is going to be deleted.
    //
    OnChildKtlSystemDeactivated();

    //
    // The memory for the _ChildKtlSystem object is allocated in the parent KTL system.
    // Delete it now.
    //
    _delete(_ChildKtlSystem);
    _ChildKtlSystem = nullptr;

    //
    // Delete this clean up object. Its responsibility is to clean up _ChildKtlSystem.
    // _ChildKtlSystem is gone now.
    //
    _delete(this);
}

const KTagType KtlSystemChild::ThisTypeTag = "SysChild";
}

