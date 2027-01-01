// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.system;
import std;
export import opensf.ktl.core;

// KAllocator refers to the global KtlSystem type even in a Core-only build.
export extern "C++" {
class KThreadPool;

class KtlSystem : public KtlSystemCore
{
    friend KtlSystemBase;

public:
    static ktl::StatusCode Initialize(KtlSystem** OptResultSystem = nullptr);
    static ktl::StatusCode Initialize(bool EnableVNetworking, KtlSystem** OptResultSystem = nullptr);
    static void Shutdown(std::uint32_t TimeoutInMs = 5000);

    // Only valid in test environments after Initialize().
    static KtlSystem& GetDefaultKtlSystem();
    static constexpr std::uint32_t InfiniteTime = std::numeric_limits<std::uint32_t>::max();

    // Activation blocks until the system is usable or fails. Do not run it on a KTL pool thread.
    // Pass InfiniteTime to disable the timeout and check Status() on return.
    virtual void Activate(std::uint32_t MaxActiveDurationInMsecs) = 0;
    virtual void Deactivate(std::uint32_t MaxDeactiveDurationInMsecs) = 0;

    virtual opensf::guid GetInstanceId() = 0;
    virtual KThreadPool& DefaultThreadPool() = 0;
    virtual KThreadPool& DefaultSystemThreadPool() = 0;

    virtual ktl::StatusCode RegisterGlobalObject(const wchar_t* ObjectName, KSharedBase& Object) = 0;
    virtual void UnregisterGlobalObject(const wchar_t* ObjectName) = 0;
    virtual KSharedBase::SPtr GetGlobalObjectSharedBase(const wchar_t* ObjectName) = 0;

    template <class T>
    KSharedPtr<T> GetGlobalObject(const wchar_t* ObjectName)
    {
        KSharedPtr<KSharedBase> object = GetGlobalObjectSharedBase(ObjectName);
        return (T*) (object.RawPtr());
    }

    virtual void SetStrictAllocationChecks(bool AllocationChecksOn) = 0;
    virtual bool GetStrictAllocationChecks() = 0;
    virtual void SetDefaultSystemThreadPoolUsage(bool OnOrOff) = 0;
    virtual bool GetDefaultSystemThreadPoolUsage() = 0;

    static bool IsCurrentThreadOwned();
    static KAllocator& GlobalNonPagedAllocator();
    static KAllocator& GlobalPagedAllocator();

protected:
    KtlSystem();
    ~KtlSystem() override;
};
}
