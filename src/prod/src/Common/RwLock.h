// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <condition_variable>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <sal.h>
#include "Common/macro.h"
#include "Common/ScopedResourceOwner.h"
#include "Common/StringLiteral.h"

#ifdef LOCKTRACE

#define GENERIC_RWLOCK(lockNameTraits, lockVar) Common::RWLockWrapper<lockNameTraits> lockVar


#define LOCKNAME_TRAITS_FUNC(lockName)          static char const* GetLockName() { return #lockName; }

#define LOCKNAME_TRAITS(lockName, lockVar)      public: \
        struct lockVar##Traits \
        { \
            LOCKNAME_TRAITS_FUNC(lockName) \
        }; \
        private: \

#define RWLOCK(lockName, lockVar)               LOCKNAME_TRAITS(lockName, lockVar) \
                                                GENERIC_RWLOCK(lockVar##Traits, lockVar)

#define MUTABLE_RWLOCK(lockName, lockVar)       LOCKNAME_TRAITS(lockName, lockVar) \
                                                mutable GENERIC_RWLOCK(lockVar##Traits, lockVar)

#define STATIC_RWLOCK(lockName, lockVar)        LOCKNAME_TRAITS(lockName, lockVar) \
                                                static GENERIC_RWLOCK(lockVar##Traits, lockVar)

#define STATIC_RWLOCK_DEFINE(className, lockVar)    Common::RWLockWrapper<className::lockVar##Traits> className::lockVar

#define LOCKAPI                                 virtual void

#define LOCKNAME_TEMPLATE_TRAITS(traitName)     template <class T> struct traitName {  static char const* GetLockName(); };

#define LOCKNAME_TEMPLATE_TRAITS_LIST(traitName, className, lockName)    template <> struct traitName<className> {  LOCKNAME_TRAITS_FUNC(lockName); };

#else

#define GENERIC_RWLOCK(lockNameTraits, lockVar) Common::RwLock lockVar

#define LOCKNAME_TRAITS_FUNC(lockName)

#define RWLOCK(lockName, lockVar)               Common::RwLock lockVar
#define MUTABLE_RWLOCK(lockName, lockVar)       mutable Common::RwLock lockVar
#define STATIC_RWLOCK(lockName, lockVar)        static Common::RwLock lockVar
#define STATIC_RWLOCK_DEFINE(className, lockVar)    Common::RwLock className::lockVar

#define LOCKAPI                                 void

#define LOCKNAME_TEMPLATE_TRAITS(traitName)

#define LOCKNAME_TEMPLATE_TRAITS_LIST(traitName, className, lockName)

#endif  // LOCKTRACE

namespace Common
{
    class TimeSpan;

    class RWLockBase
    {
        DENY_COPY_ASSIGNMENT(RWLockBase)
    public:
        typedef AcquireSharedTraits<RWLockBase>        AcquireSharedTraitsT;
        typedef AcquireExclusiveTraits<RWLockBase>     AcquireExclusiveTraitsT;

        RWLockBase() = default;

        // Copies and moves of the containing object must start with a fresh lock.
        RWLockBase(RWLockBase const &) : RWLockBase() {}

        RWLockBase(RWLockBase &&) : RWLockBase() {}

#ifdef DBG
        virtual ~RWLockBase()
        {
            dtor_ = true;
        }

#endif
        _Acquires_exclusive_lock_(lock_)
        LOCKAPI AcquireExclusive(); 

        _Releases_exclusive_lock_(lock_)
        LOCKAPI ReleaseExclusive();

        _Acquires_shared_lock_(lock_)
        LOCKAPI AcquireShared();

        _Releases_shared_lock_(lock_)
        LOCKAPI ReleaseShared();

    protected:

        std::shared_mutex lock_;

    private:

#ifdef DBG
        void CheckOwners();
        void AddOwner();
        void RemoveOwner();

        std::set<int> owners_;
        std::mutex ownerSetLock_;
        bool dtor_ = false;
#else
    #define CheckOwners()
    #define AddOwner()
    #define RemoveOwner()
#endif
    };

    extern Common::StringLiteral const TraceAcquireExclusive;
    extern Common::StringLiteral const TraceReleaseExclusive;
    extern Common::StringLiteral const TraceAcquireShared;
    extern Common::StringLiteral const TraceReleaseShared;

    struct RwLockTracer
    {
        static void TraceLock(StringLiteral type, void* address, char const* lockName);
    };

    template<typename LockNameTraitsT>
    class RWLockWrapper : public RWLockBase
    {
        DENY_COPY(RWLockWrapper);

    public:
        RWLockWrapper() : RWLockBase() {}

        LOCKAPI AcquireExclusive()
        {
            RWLockBase::AcquireExclusive();
            RwLockTracer::TraceLock(TraceAcquireExclusive, &lock_, LockNameTraitsT::GetLockName());
        }

        LOCKAPI ReleaseExclusive()
        {
            RwLockTracer::TraceLock(TraceReleaseExclusive, &lock_, LockNameTraitsT::GetLockName());
            RWLockBase::ReleaseExclusive();
        }

        LOCKAPI AcquireShared()
        {
            RWLockBase::AcquireShared();
            RwLockTracer::TraceLock(TraceAcquireShared, &lock_, LockNameTraitsT::GetLockName());
        }

        LOCKAPI ReleaseShared()
        {
            RwLockTracer::TraceLock(TraceReleaseShared, &lock_, LockNameTraitsT::GetLockName());
            RWLockBase::ReleaseShared();
        }
    };

    typedef RWLockBase NonRecursiveRWLock;
    typedef NonRecursiveRWLock NonRecursiveExclusiveLock;

    typedef ScopedResOwner<NonRecursiveRWLock, NonRecursiveRWLock::AcquireSharedTraitsT> AcquireNonRecursiveSharedLock;
    typedef ScopedResOwner<NonRecursiveRWLock, NonRecursiveRWLock::AcquireExclusiveTraitsT> AcquireNonRecursiveExclusiveLock;

    typedef NonRecursiveRWLock RwLock;
    typedef RwLock ExclusiveLock;

    class AcquireReadLock
    {
    public:
        explicit AcquireReadLock(RwLock & rw) : owner_(&rw) {}
    private:
        AcquireNonRecursiveSharedLock owner_;
    };

    class AcquireWriteLock
    {
    public:
        explicit AcquireWriteLock(RwLock & rw) : owner_(&rw) {}
    private:
        AcquireNonRecursiveExclusiveLock owner_;
    };

    typedef AcquireWriteLock AcquireExclusiveLock;

    class Mutex
    {
        DENY_COPY(Mutex);

    public:

        Mutex() = default;

        LOCKAPI Acquire()
        {
            mutex_.lock();
        }

        LOCKAPI Release()
        {
            mutex_.unlock();
        }

        std::mutex::native_handle_type GetRawPointer()
        {
            return mutex_.native_handle();
        }

    private:
        friend class ConditionVariable;
        std::mutex mutex_;
    };

#define MUTABLE_MUTEX(lockName, lockVar)   mutable Common::Mutex lockVar

    typedef ScopedResOwner<Mutex> AcquireMutexLock;

    class ConditionVariable
    {
        DENY_COPY(ConditionVariable);

    public:
        ConditionVariable(Mutex & lock) : lock_(lock.mutex_) {}

        void Sleep(TimeSpan timeout);

        void Wake()
        {
            condition_.notify_one();
        }

    private:
        std::mutex & lock_;
        std::condition_variable condition_;
    };

} //namespace Common

