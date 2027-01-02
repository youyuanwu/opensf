/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    ktl.h

    Description:
      Kernel Template Library (KTL): Compatibility macros for legacy callers

    History:
      raymcc          16-Aug-2010         Initial version.

--*/


#pragma once

#define OPENSF_KTL_ABI

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <coroutine>
#include <limits.h>
#include <mutex>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <type_traits>
#include <utility>
#include <wchar.h>

template <typename T, size_t N> char(*RtlpNumberOf(T(&)[N]))[N];

#define RTL_NUMBER_OF_V2(A)  (sizeof(*RtlpNumberOf(A)))

#define ARRAYSIZE(A)  RTL_NUMBER_OF_V2(A)

#define FIELD_OFFSET(type, field)  offsetof(type, field)

#ifndef FIELD_SIZE
#define FIELD_SIZE(type, field) (sizeof(((type *)0)->field))
#endif
#ifndef __min
#define __min(a,b)  (((a) < (b)) ? (a) : (b))
#endif
#ifndef __max
#define __max(a,b)  (((a) > (b)) ? (a) : (b))
#endif

#define FAILABLE
#define NOFAIL
#define K_DENY_ASSIGNMENT(class_name) private: class_name& operator = (class_name const&);
#define K_DENY_COPY_CONSTRUCTOR(class_name) private: class_name(class_name const&);
#define K_DENY_COPY(class_name) K_DENY_ASSIGNMENT(class_name); K_DENY_COPY_CONSTRUCTOR(class_name)
#define K_NO_DYNAMIC_ALLOCATE() private:void *operator new(size_t); private:void operator delete(void*);

namespace KtlIfExistsUtil
{
    namespace detail
    {
        struct NilType
        {
        };

        template <typename T>
        struct IsNilType
        {
            static const bool value = false;
        };

        template <>
        struct IsNilType<NilType>
        {
            static const bool value = true;
            typedef void True;
        };
    }

    template <typename T, class Enable = void>
    struct TestExists
    {
        typedef T Type;
    };

    template <typename T>
    struct TestExists<T, typename std::enable_if<!std::is_class<T>::value >::type>
    {
        typedef detail::NilType Type;
    };
};

#define IMPLEMENTS(T, func)   KtlIfExistsUtil::TestExists<T>::Type::func

#define abstract
#define sealed

#include <kstatus.h>

import opensf.ktl;

#define K_UNIQUE_NAME_2(x,y) x##y
#define K_UNIQUE_NAME_1(x,y) K_UNIQUE_NAME_2(x,y)
#define K_MAKE_UNIQUE_NAME(x) K_UNIQUE_NAME_1(x,__COUNTER__)

// Legacy break and continue statements both leave the lock block.
#define K_LOCK_BLOCK_IMPL(lock, guard) \
    for (std::unique_lock guard{lock}; guard.owns_lock(); guard.unlock())
#define K_LOCK_BLOCK(lock) K_LOCK_BLOCK_IMPL(lock, K_MAKE_UNIQUE_NAME(_localHiddenLock))

#if DBG
#define KAssert(expr) ((expr) ? true : (__builtin_debugtrap(), false))
#else
#define KAssert(expr) ((void)0)
#endif

// Preserve expression text and overloaded operator! for legacy conditions.
#define KFatal(_exp) ::ktl::Invariant(!!(_exp), #_exp)
#define KInvariant(_exp) KFatal(_exp)

#ifndef K_UseResumable
#define K_UseResumable
#endif
using std::coroutine_handle;
using std::suspend_always;
using std::suspend_never;

#include <kpointer.h>

#define K_RUNTIME_TYPED(Class) \
    public: \
    const char* _TypeInquiry_() { return __FUNCTION__; } \
    bool IsType(KRTT::TypeAddr candidate) override \
    { \
        return candidate == static_cast<KRTT::TypeAddr>(&Class::_TypeInquiry_) || __super::IsType(candidate); \
    }

#define KFinally ::ktl::ScopeExit K_MAKE_UNIQUE_NAME(_ktlCleanup)

// Legacy entry points hold the activity or shared reference until scope exit.
#define __KAsync$ApiEntry(ClosedRetExp) if (!this->TryAcquireActivities()) ClosedRetExp; KFinally([&] { this->ReleaseActivities(); });
#define __KAsync$VoidEntry() this->AcquireActivities(); KFinally([&] { this->ReleaseActivities(); });
#define __KShared$ApiEntry() this->AddRef(); KFinally([&] { this->Release(); });
#define KAsync$ApiEntry() __KAsync$ApiEntry(return K_STATUS_API_CLOSED);
#define KAsync$VoidEntry() __KAsync$VoidEntry();
#define KShared$ApiEntry() __KShared$ApiEntry();
#define KCoAsync$ApiEntry() __KAsync$ApiEntry(co_return {(ktl::StatusCode)K_STATUS_API_CLOSED});
#define KCoAsync$TaskEntry() __KAsync$VoidEntry();
#define KCoShared$ApiEntry() __KShared$ApiEntry();

// Deferred closure waits for service activities; ordinary closure uses context activities.
#define __KService$ApiEntry(ClosedRetExp, Deferred) \
    bool const KService$Deferred = (Deferred); \
    if (!(KService$Deferred ? this->TryAcquireServiceActivity() : this->TryAcquireActivities())) { ClosedRetExp; } \
    KFinally([&] { if (KService$Deferred) this->ReleaseServiceActivity(); else this->ReleaseActivities(); })
#define __KService$VoidEntry(Deferred) \
    bool const KService$Deferred = (Deferred); \
    if (KService$Deferred) { KInvariant(this->TryAcquireServiceActivity()); } else { this->AcquireActivities(); } \
    KFinally([&] { if (KService$Deferred) this->ReleaseServiceActivity(); else this->ReleaseActivities(); })
#define KService$ApiEntry(Deferred) __KService$ApiEntry(return K_STATUS_API_CLOSED, Deferred);
#define KService$VoidEntry(Deferred) __KService$VoidEntry(Deferred);
#define KCoService$TaskEntry(Deferred) __KService$VoidEntry(Deferred);
#define KCoService$ApiEntry(Deferred) __KService$ApiEntry(co_return {(ktl::StatusCode)K_STATUS_API_CLOSED}, Deferred);

#include <ktrace.h>

