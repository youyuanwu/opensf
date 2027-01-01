/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    ktl.h

    Description:
      Kernel Tempate Library (KTL): Primary header file

      Generic definitions and all other includes

    History:
      raymcc          16-Aug-2010         Initial version.

--*/


#pragma once

#pragma warning(push)

//
// Disable harmless /W4 warnings
//
#pragma warning(disable:4481)   // C4481: nonstandard extension used: override specifier 'override'
#pragma warning(disable:4239)   // C4239: nonstandard extension used : 'token' : conversion from 'type' to 'type'

#include <cstddef>
#include <coroutine>
#include <mutex>
#include <string>
#include <type_traits>
#include <utility>
#include <KtlAbi.h>
#include <wchar.h>
#include <new>

template <typename T, size_t N> char(*RtlpNumberOf(T(&)[N]))[N];

#define RTL_NUMBER_OF_V2(A)  (sizeof(*RtlpNumberOf(A)))

#define ARRAYSIZE(A)  RTL_NUMBER_OF_V2(A)

#define FIELD_OFFSET(type, field)  offsetof(type, field)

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

#include <ktlcommon.h>
#include <kstatus.h>

import opensf.ktl.dom;
import opensf.ktl.deferred;
import opensf.ktl.queues;
import opensf.ktl.quota;
import opensf.ktl.rtti;
import opensf.ktl.service;
import opensf.ktl.timer;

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

#include <kfinally.h>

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

#include <kblockfile.h>
#include <kvolumenamespace.h>
#include <KBlockDevice.h>
#include <ktrace.h>
#include <KtlSystem.h>

#include <kstream.h>
#include <kfilestream.h>

#pragma warning(pop)

