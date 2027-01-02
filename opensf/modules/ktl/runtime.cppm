/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.runtime

    Description:
        Types and definition published by the KtlSystemBase class

    History:
        richhas            14-July-2011         Initial version.

--*/

export module opensf.ktl.runtime;
import std;
export import opensf.ktl.text;

// Core forward-declares KtlSystemBase for its allocator contracts.
export extern "C++" {

//* KtlSysBaseNonPageAlignedAllocator
class KtlSysBaseNonPageAlignedAllocator : public KtlCoreNonPageAlignedAllocator
{
public:
    using KtlCoreNonPageAlignedAllocator::KtlCoreNonPageAlignedAllocator;

    ~KtlSysBaseNonPageAlignedAllocator() override;
};

//* KtlSysBasePageAlignedAllocator
class KtlSysBasePageAlignedAllocator : public KtlCorePageAlignedAllocator
{
public:
    KtlSysBasePageAlignedAllocator(KtlSystemBase* const System);
    ~KtlSysBasePageAlignedAllocator() override;
};

//* KtlSystemBase
class KtlSystemBase : public KtlSystem
{
public:
    // BUG, richhas, xxxxx, allow the various heaps to be limited in size; default to unlimited
    // BUG, richhas, xxxxx, allow the various thread pool threads to be limited; default to thread pool limits
    KtlSystemBase(/* [in] */ const opensf::guid& InstanceId, std::uint32_t ThreadPoolThreadLimit = 0);

    ~KtlSystemBase() override;

    void
    Activate(/* [in] */ std::uint32_t MaxActiveDurationInMsecs) override; // keeps thread until error or safe to start using the environment

    void
    Deactivate(/* [in] */ std::uint32_t MaxDeactiveDurationInMsecs) override;

    opensf::guid
    GetInstanceId() override;

    KAllocator&
    NonPagedAllocator() override;

    KAllocator&
    PagedAllocator() override;

    KAllocator&
    PageAlignedRawAllocator() override;

    KThreadPool&
    DefaultThreadPool() override;

    KThreadPool&
    DefaultSystemThreadPool() override;

    ktl::StatusCode
    RegisterGlobalObject(
        /* [in][string] */ const wchar_t* ObjectName,
        /* [in][out] */ KSharedBase& Object) override;

    void
    UnregisterGlobalObject(/* [in][string] */ const wchar_t* ObjectName) override;

    KSharedBase::SPtr
    GetGlobalObjectSharedBase(/* [in][string] */ const wchar_t* ObjectName) override;

    void
    SetStrictAllocationChecks(bool AllocationChecksOn) override;

    bool
    GetStrictAllocationChecks() override;

    // Individual async contexts can override the system thread pool default.
    void
    SetDefaultSystemThreadPoolUsage(bool OnOrOff) override;

    bool
    GetDefaultSystemThreadPoolUsage() override;

    void SetEnableAllocationCounters(bool ToEnabled) override;

    static KNodeList<KtlSystemBase>&
    GetKtlSystemBases();

    // Returns nullptr if not found. NOTE: If non-nullptr returned, it is up to the application to keep that pointer valid
    static KtlSystemBase* TryFindKtlSystem(/* [in] */ opensf::guid& ForId);

    static void
    DebugOutputKtlSystemBases();

    static std::atomic<std::int32_t> CountOfSystemInstances;

protected:
    //* Derivation override API

    //  Allow the derivation aspects to activate to a safe point - useful work can be done by
    //  the caller of KtlSystem::Activate().
    //
    //  Parameters:
    //      MaxActiveDurationInMsecs - Max duration the derivation is allowed to activate to
    //                                 a useful state.
    //                                 A value of KtlSystem::InfiniteTime indicates no timeout
    //                                 should be applied.
    //
    //  Return:
    //      Status() is set to the return value.
    //          NOTE: The public API will be non-functional if Status() != STATUS_SUCCESS
    //
    //  Default behavior: Returns STATUS_SUCCESS
    //
    virtual ktl::StatusCode
    StartSystemInstance(/* [in] */ std::uint32_t MaxActiveDurationInMsecs);

    //  Inform the derivation that it should trigger a complete shutdown of its resources.
    //
    //  Description:
    //      It is assumed that the derivation will not keep this thread but only triggers
    //      a (shutdown). This should result in ALL allocated memory being released. This
    //      implies that all thread pool activity will also stop given there is not application
    //      (derivation) state. The KtlSystemBase implementation does the following during the
    //      KtlSystem::Deactivate() call:
    //          1) Computes the time when it should give up wait for the derivation to free all
    //             of its memory allocations.
    //          2) It informs the derivation via this method to start total shutdown.
    //          3) It waits for all application heaps to go empty (if not already) - or timeout.
    //          4) It waits for all thread pool activity to cease - or timeout.
    //          5) It triggers eventual dtor of the instance's thread pools.
    //          6) It waits for for the thread pools to dtor - or timeout.
    //          7) It releases it's internal heaps.
    //
    //      If a timeout is detected, TimeoutDuringDeactivation() is called allowing the derivation
    //      to control how deactivation timeouts are handled. If TimeoutDuringDeactivation() returns,
    //      the instance's Status() is set to STATUS_UNSUCCESSFUL - disabling it's public API supporting
    //      memory allocations.
    //
    //  Return:
    //      Any non-successful status will cause Status() to be set to that value.
    //
    //  Default Behavior:
    //      Returns STATUS_SUCCESS.
    //
    virtual ktl::StatusCode
    StartSystemInstanceShutdown();

    //  Allow the derivation to handle a timeout situation during the deactivation process.
    //
    //  Description:
    //      If a timeout is detected during deactivation, TimeoutDuringDeactivation() is called allowing
    //      the derivation to control how deactivation timeouts are handled. If TimeoutDuringDeactivation()
    //      returns, the instance's Status() is set to STATUS_UNSUCCESSFUL - disabling it's public API
    //      supporting memory allocations.
    //
    //  Default Behavior:   FAIL-FASTS
    //
    virtual
    void
    TimeoutDuringDeactivation();

    virtual
    void
    DumpSystemInstanceDebugInfo();

private:
	friend KtlSystem;

    KtlSystemBase() = delete;

    void
    DumpDebugInfo();

    void
    DumpDebugInstanceId(std::uint8_t* Result);     // Result must point to UCHAR[SizeOfAsciiGUIDStr];

    static KNodeList<KtlSystemBase>*
    UnsafeGetKtlSystemBases();

private:
    static ktl::TrackedMutex     gs_GlobalLock;
    static std::uint32_t const                SizeOfAsciiGUIDStr = 32 + 7;

private:

    struct ObjectEntryKey {

        static
        std::int32_t
        Compare(
            /* [in] */ ObjectEntryKey& First,
            /* [in] */ ObjectEntryKey& Second
            );

        KTableEntry TableEntry;
        const wchar_t* String;

    };

    class ObjectEntry : public ObjectEntryKey {
    public:
        KWString ObjectName;
        KSharedBase::SPtr Object;

        ObjectEntry(KAllocator& Alloc) : ObjectName(Alloc) {}
    };

    typedef KNodeTable<ObjectEntry, ObjectEntryKey>          ObjectTable;

    std::mutex                       _ThisLock;
    KListEntry                      _KtlSystemsListEntry;
    bool volatile                _IsActive;
    const opensf::guid                      _InstanceId;
    bool _IsSystemThreadPoolDefault;

    bool _AllocationChecksOn;

    KtlSysBaseNonPageAlignedAllocator  _SystemHeap{this};
    KtlSysBaseNonPageAlignedAllocator* _NonPagedThreadPoolAllocator = nullptr;
    KtlSysBaseNonPageAlignedAllocator* _NonPagedAllocator = nullptr;
    KtlSysBaseNonPageAlignedAllocator* _PagedAllocator = nullptr;
    KtlSysBasePageAlignedAllocator*    _RawPageAlignedAllocator = nullptr;
    KThreadPool::SPtr               _ThreadPool;
    KThreadPool::SPtr               _SystemThreadPool;


    //
    // General object table.
    //

    ObjectTable::CompareFunction    _ObjectCompare;
    ObjectTable                     _ObjectTable;

};

//
// A KtlSystemChildCleanup object is used to deactivate and clean up all resources related to a child KTL system.
// It is allocated from the memory pool of a parent KTL system and runs in the parent KTL system's thread pool.
//
// KtlSystemChildCleanup::RunCleanup() can be used to construct a KtlSystemChild::ShutdownCallback delegate.
//

class KtlSystemChild;

class KtlSystemChildCleanup : public KThreadPool::WorkItem
{
    KtlSystemChildCleanup(KtlSystemChildCleanup const&) = delete;
    KtlSystemChildCleanup& operator=(KtlSystemChildCleanup const&) = delete;

public:

    KtlSystemChildCleanup(
        /* [in] */ KtlSystem& ParentKtlSystem
        );

    void
    RunCleanup(
        /* [in] */ KtlSystemChild& ChildKtlSystem,
        /* [in] */ std::uint32_t MaxDeactiveDurationInMsecs
        );

protected:

    friend void ::_delete<KtlSystemChildCleanup>(KtlSystemChildCleanup* HeapObj);
    friend class KThreadPool;

    //
    // Disallow stack construction.
    // The cleanup object's lifetime is much longer than a function call.
    //
    KtlSystemChildCleanup() = delete;
    ~KtlSystemChildCleanup() override;

    //
    // KThreadPool::WorkItem method
    //
    void Execute() override;

    //
    // Notify the derived class that the child KTL system has been deactivated and is going to be deleted.
    //
    virtual void OnChildKtlSystemDeactivated() {}

    KtlSystem&          _ParentKtlSystem;
    KtlSystemChild*     _ChildKtlSystem;
    std::uint32_t               _ChildDeactivateTimeInMsecs;
};

//
// This class represents a 'child' KTL system allocated by a 'parent' KTL system.
//
// A 'parent' KTL system can spawn many 'child' KTL systems. For each child, the parent
// allocates a KtlSystemChild object and a KtlSystemChild::ShutdownCallback delegate object from its own memory pool.
//
// When a child KTL system is no longer needed, any code inside or outside of the child KTL system
// can safely call KtlSystemChild::Shutdown() to free all resources related to the child KTL system.
//
// The lifetime of the parent KTL system is assumed to be longer than any of its child KTL system.
//
// Because the shutdown delegate object and child KTL system object are allocated from the parent's memory pool,
// the parent's built-in leak detection, waiting for resource drain during deactivation etc. all apply.
//

class KtlSystemChild : public KtlSystemBase
{
public:

    typedef KDelegate<void(
        /* [in] */ KtlSystemChild& ChildKtlSystem,
        /* [in] */ std::uint32_t MaxDeactiveDurationInMsecs
        )> ShutdownCallback;

    KtlSystemChild(
        /* [in] */ opensf::guid& InstanceId,
        /* [in] */ ShutdownCallback Callback
        ) : KtlSystemBase(InstanceId), _ShutdownCallback(Callback)
    {
        SetTypeTag(ThisTypeTag);
    }

    ~KtlSystemChild() override = default;

    void
    Shutdown(
        /* [in] */ std::uint32_t MaxDeactiveDurationInMsecs = 5000
        )
    {
        //
        // The delegate is assumed to be allocated and run outside of this child KTL system.
        // Its lifetime is longer than this child KTL system.
        //
        _ShutdownCallback(*this, MaxDeactiveDurationInMsecs);
    }

    static const KTagType ThisTypeTag;

protected:
    ShutdownCallback _ShutdownCallback;
};
}
