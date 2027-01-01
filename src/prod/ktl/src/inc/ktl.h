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
import opensf.ktl.async;

#include <kpointer.h>
#include <krtt.h>

#include <kfinally.h>
#include <KResumable.h>
#include <kdeferredcall.h>
#include <KAsyncEvent.h>

#include <ksynchronizer.h>
#include <kblockfile.h>
#include <KTimer.h>
#include <kvolumenamespace.h>
#include <KBlockDevice.h>
#include <KAsyncQueue.h>

#include <KQuotaGate.h>
#include <ktrace.h>
#include <KtlSystem.h>

#include <KAsyncService.h>

#include <kstream.h>
#include <kfilestream.h>

#pragma warning(pop)

